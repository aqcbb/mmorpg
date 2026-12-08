#include "save/Serialization.h"
#include <sstream>
#include <cctype>

namespace {

    std::string escapeStr(const std::string& s) {
        std::string out;
        out.reserve(s.size());
        for (char c : s) {
            if (c == '"') out += "\\\"";
            else if (c == '\\') out += "\\\\";
            else if (c == '\n') out += "\\n";
            else if (c == '\r') out += "\\r";
            else if (c == '\t') out += "\\t";
            else out += c;
        }
        return out;
    }

    class JsonParser {
        const std::string& src_;
        size_t pos_ = 0;

        void skipWs() {
            while (pos_ < src_.size() && std::isspace(static_cast<unsigned char>(src_[pos_]))) ++pos_;
        }
        char peek() {
            skipWs();
            if (pos_ >= src_.size()) throw std::runtime_error("Unexpected end of JSON");
            return src_[pos_];
        }
        char get() {
            char c = peek();
            ++pos_;
            return c;
        }
        std::string parseRawString() {
            if (get() != '"') throw std::runtime_error("Expected '\"'");
            std::string res;
            while (pos_ < src_.size()) {
                char c = src_[pos_++];
                if (c == '"') return res;
                if (c == '\\') {
                    if (pos_ >= src_.size()) throw std::runtime_error("Unterminated escape");
                    char esc = src_[pos_++];
                    if (esc == '"') res += '"';
                    else if (esc == '\\') res += '\\';
                    else if (esc == 'n') res += '\n';
                    else if (esc == 'r') res += '\r';
                    else if (esc == 't') res += '\t';
                    else res += esc;
                }
                else {
                    res += c;
                }
            }
            throw std::runtime_error("Unterminated string literal");
        }
        JsonValue parseNumber() {
            skipWs();
            size_t start = pos_;
            if (pos_ < src_.size() && src_[pos_] == '-') ++pos_;
            while (pos_ < src_.size() && std::isdigit(static_cast<unsigned char>(src_[pos_]))) ++pos_;
            if (start == pos_) throw std::runtime_error("Invalid number");
            JsonValue v;
            v.type = JsonValue::Type::Number;
            v.numVal = std::stoi(src_.substr(start, pos_ - start));
            return v;
        }
        JsonValue parseArray() {
            get();
            JsonValue arr;
            arr.type = JsonValue::Type::Array;
            if (peek() == ']') { get(); return arr; }
            while (true) {
                arr.arrayVal.push_back(parseValue());
                char next = get();
                if (next == ']') break;
                if (next != ',') throw std::runtime_error("Expected ',' or ']'");
            }
            return arr;
        }
        JsonValue parseObject() {
            get();
            JsonValue obj;
            obj.type = JsonValue::Type::Object;
            if (peek() == '}') { get(); return obj; }
            while (true) {
                std::string key = parseRawString();
                if (get() != ':') throw std::runtime_error("Expected ':'");
                obj.objectVal[key] = parseValue();
                char next = get();
                if (next == '}') break;
                if (next != ',') throw std::runtime_error("Expected ',' or '}'");
            }
            return obj;
        }
    public:
        explicit JsonParser(const std::string& src) : src_(src) {}
        JsonValue parseValue() {
            char c = peek();
            if (c == '{') return parseObject();
            if (c == '[') return parseArray();
            if (c == '"') { JsonValue v; v.type = JsonValue::Type::String; v.strVal = parseRawString(); return v; }
            if (c == 't' && src_.compare(pos_, 4, "true") == 0) { pos_ += 4; JsonValue v; v.type = JsonValue::Type::Bool; v.boolVal = true; return v; }
            if (c == 'f' && src_.compare(pos_, 5, "false") == 0) { pos_ += 5; JsonValue v; v.type = JsonValue::Type::Bool; v.boolVal = false; return v; }
            if (c == 'n' && src_.compare(pos_, 4, "null") == 0) { pos_ += 4; return JsonValue{}; }
            if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) return parseNumber();
            throw std::runtime_error("Unexpected token in JSON");
        }
        void ensureEnd() {
            skipWs();
            if (pos_ != src_.size()) throw std::runtime_error("Trailing garbage after JSON root");
        }
    };

    void writeStringArray(std::ostringstream& oss, const std::vector<std::string>& items) {
        oss << "[";
        for (size_t i = 0; i < items.size(); ++i) {
            oss << "\"" << escapeStr(items[i]) << "\"";
            if (i + 1 < items.size()) oss << ", ";
        }
        oss << "]";
    }

}

JsonValue parseJsonStrict(const std::string& text) {
    JsonParser parser(text);
    JsonValue root = parser.parseValue();
    parser.ensureEnd();
    return root;
}

std::string buildSaveJson(const std::vector<UnitData>& units,
    const BaseData& base,
    const MapData& map,
    const std::vector<NeutralObjectData>& objects,
    const GameProgressData& progress) {
    std::ostringstream json;
    json << "{\n  \"units\": [\n";
    for (size_t i = 0; i < units.size(); ++i) {
        const auto& u = units[i];
        json << "    { \"id\": " << u.id << ", \"type\": " << u.type
            << ", \"health\": " << u.health << ", \"maxHealth\": " << u.maxHealth
            << ", \"attack\": " << u.attack << ", \"armor\": " << u.armor
            << ", \"x\": " << u.x << ", \"y\": " << u.y
            << ", \"currentOrder\": \"" << escapeStr(u.currentOrder) << "\""
            << ", \"actionPoints\": " << u.actionPoints
            << ", \"state\": " << u.state << ", \"statusDuration\": " << u.statusDuration
            << ", \"poisonDamage\": " << u.poisonDamage << " }";
        if (i + 1 < units.size()) json << ",";
        json << "\n";
    }
    json << "  ],\n  \"base\": {\n";
    json << "    \"health\": " << base.health << ", \"maxUnits\": " << base.maxUnits
        << ", \"defenseLevel\": " << base.defenseLevel << ", \"currentUnits\": " << base.currentUnits
        << ", \"wood\": " << base.wood << ", \"metal\": " << base.metal << ", \"energy\": " << base.energy << ",\n";
    json << "    \"buildings\": [\n";
    for (size_t i = 0; i < base.buildings.size(); ++i) {
        const auto& b = base.buildings[i];
        json << "      { \"id\": " << b.id << ", \"type\": \"" << escapeStr(b.type) << "\""
            << ", \"health\": " << b.health << ", \"x\": " << b.x << ", \"y\": " << b.y
            << ", \"buildProgress\": " << b.buildProgress << ", \"level\": " << b.level << " }";
        if (i + 1 < base.buildings.size()) json << ",";
        json << "\n";
    }
    json << "    ]\n  },\n  \"objects\": [\n";
    for (size_t i = 0; i < objects.size(); ++i) {
        const auto& o = objects[i];
        json << "    { \"type\": \"" << escapeStr(o.type) << "\", \"x\": " << o.x << ", \"y\": " << o.y
            << ", \"isUsed\": " << (o.isUsed ? "true" : "false") << ", \"charges\": " << o.charges << " }";
        if (i + 1 < objects.size()) json << ",";
        json << "\n";
    }
    json << "  ],\n  \"map\": {\n";
    json << "    \"width\": " << map.width << ", \"height\": " << map.height << ",\n    \"terrainTypes\": [\n";
    for (int y = 0; y < map.height; ++y) {
        json << "      [";
        for (int x = 0; x < map.width; ++x) {
            json << map.terrainTypes[y][x];
            if (x + 1 < map.width) json << ", ";
        }
        json << "]";
        if (y + 1 < map.height) json << ",";
        json << "\n";
    }
    json << "    ]\n  },\n  \"progress\": {\n";
    json << "    \"currentResearch\": \"" << escapeStr(progress.currentResearch) << "\",\n";
    json << "    \"researchProgress\": " << progress.researchProgress << ",\n";
    json << "    \"completedTechs\": "; writeStringArray(json, progress.completedTechs); json << ",\n";
    json << "    \"productionQueue\": "; writeStringArray(json, progress.productionQueue); json << ",\n";
    json << "    \"activeMissions\": "; writeStringArray(json, progress.activeMissions); json << ",\n";
    json << "    \"turnNumber\": " << progress.turnNumber << ", \"dayNumber\": " << progress.dayNumber
        << ", \"timeOfDay\": " << progress.timeOfDay << "\n  }\n}\n";
    return json.str();
}

UnitData deserializeUnit(const JsonValue& obj) {
    UnitData u;
    u.id = obj.asInt("id");
    u.type = obj.asInt("type");
    u.health = obj.asInt("health");
    u.maxHealth = obj.asInt("maxHealth");
    u.attack = obj.asInt("attack");
    u.armor = obj.asInt("armor");
    u.x = obj.asInt("x");
    u.y = obj.asInt("y");
    u.currentOrder = obj.asString("currentOrder");
    u.actionPoints = obj.asInt("actionPoints", 1);
    u.state = obj.asInt("state");
    u.statusDuration = obj.asInt("statusDuration");
    u.poisonDamage = obj.asInt("poisonDamage");
    return u;
}

BuildingData deserializeBuilding(const JsonValue& obj) {
    BuildingData b;
    b.id = obj.asInt("id");
    b.type = obj.asString("type");
    b.health = obj.asInt("health");
    b.x = obj.asInt("x");
    b.y = obj.asInt("y");
    b.buildProgress = obj.asInt("buildProgress");
    b.level = obj.asInt("level", 1);
    return b;
}

NeutralObjectData deserializeObject(const JsonValue& obj) {
    NeutralObjectData o;
    o.type = obj.asString("type");
    o.x = obj.asInt("x");
    o.y = obj.asInt("y");
    o.isUsed = obj.asBool("isUsed");
    o.charges = obj.asInt("charges");
    return o;
}
