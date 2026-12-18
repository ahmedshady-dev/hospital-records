// models.h — the three things this program keeps: patients, doctors and the
// appointments that join them.
//
// Each one owns its own data and knows how to turn itself into a row for the
// CSV file and back. Nothing here touches the screen or the disk, which is why
// this part is easy to test on its own.

#pragma once

#include <string>
#include <vector>

enum class AppointmentStatus { Scheduled, Completed, Cancelled };

std::string toString(AppointmentStatus status);
bool parseStatus(const std::string& text, AppointmentStatus& out);

// "2026-03-14" and "09:30", checked against the real calendar.
bool isValidDate(const std::string& date);
bool isValidTime(const std::string& time);

class Patient {
public:
    Patient() = default;
    Patient(int id, std::string name, int age, std::string phone, std::string diagnosis);

    int id() const { return id_; }
    const std::string& name() const { return name_; }
    int age() const { return age_; }
    const std::string& phone() const { return phone_; }
    const std::string& diagnosis() const { return diagnosis_; }

    void setPhone(std::string phone);
    void setDiagnosis(std::string diagnosis);

    std::vector<std::string> toRow() const;
    static Patient fromRow(const std::vector<std::string>& row);

private:
    int id_ = 0;
    std::string name_;
    int age_ = 0;
    std::string phone_;
    std::string diagnosis_ = "not recorded";
};

class Doctor {
public:
    Doctor() = default;
    Doctor(int id, std::string name, std::string specialty);

    int id() const { return id_; }
    const std::string& name() const { return name_; }
    const std::string& specialty() const { return specialty_; }

    std::vector<std::string> toRow() const;
    static Doctor fromRow(const std::vector<std::string>& row);

private:
    int id_ = 0;
    std::string name_;
    std::string specialty_;
};

class Appointment {
public:
    Appointment() = default;
    Appointment(int id, int patientId, int doctorId, std::string date, std::string time, std::string notes);

    int id() const { return id_; }
    int patientId() const { return patientId_; }
    int doctorId() const { return doctorId_; }
    const std::string& date() const { return date_; }
    const std::string& time() const { return time_; }
    const std::string& notes() const { return notes_; }
    AppointmentStatus status() const { return status_; }

    // "2026-03-14 09:30". Because dates are written year first, comparing two
    // of these strings with < compares them in time order.
    std::string when() const { return date_ + " " + time_; }

    void cancel() { status_ = AppointmentStatus::Cancelled; }
    void complete() { status_ = AppointmentStatus::Completed; }

    std::vector<std::string> toRow() const;
    static Appointment fromRow(const std::vector<std::string>& row);

private:
    int id_ = 0;
    int patientId_ = 0;
    int doctorId_ = 0;
    std::string date_;
    std::string time_;
    std::string notes_;
    AppointmentStatus status_ = AppointmentStatus::Scheduled;
};
