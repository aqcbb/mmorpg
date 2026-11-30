#pragma once
#include <string>

enum class TimeOfDay {
	Morning,
	Day,
	Evening,
	Night
};

class TimeManager {
private:
	TimeOfDay currentTime_;
	int turnNumber_;
	int dayNumber_;
public:
	TimeManager() : currentTime_(TimeOfDay::Morning), turnNumber_(1), dayNumber_(1) {}

	void nextTurn() {
		turnNumber_++;

		if (currentTime_ == TimeOfDay::Morning) currentTime_ = TimeOfDay::Day;
		else if (currentTime_ == TimeOfDay::Day) currentTime_ = TimeOfDay::Evening;
		else if (currentTime_ == TimeOfDay::Evening) currentTime_ = TimeOfDay::Night;
		else if (currentTime_ == TimeOfDay::Night) {
			currentTime_ = TimeOfDay::Morning;
			dayNumber_++;
		}
	}

	TimeOfDay getTime() const { return currentTime_; }
	int getTurn() const { return turnNumber_; }
	int getDay() const { return dayNumber_; }

	std::string getTimeString() const {
		switch (currentTime_) {
		case TimeOfDay::Morning: return "Morning";
		case TimeOfDay::Day: return "Afternoon";
		case TimeOfDay::Evening: return "Evening";
		case TimeOfDay::Night: return "Night";
		}
		return "Unknown";
	}

	void setTimeState(int turn, int day, int timeIndex) {
		turnNumber_ = turn;
		dayNumber_ = day;
		currentTime_ = static_cast<TimeOfDay>(timeIndex);
	}
};