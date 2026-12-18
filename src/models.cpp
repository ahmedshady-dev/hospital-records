#include "models.h"

#include <cctype>
#include <cstdlib>
#include <stdexcept>

namespace {

int daysInMonth(int year, int month) {
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2) {
        const bool leap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
        return leap ? 29 : 28;
    }
    return days[month - 1];
}

bool allDigits(const std::string& text) {
    if (text.empty()) return false;
    for (const char c : text) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    }
    return true;
}

std::string trimmed(const std::string& text) {
    std::size_t begin = 0;
    std::size_t end = text.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(text[begin]))) ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) --end;
    return text.substr(begin, end - begin);
}

}  // namespace

std::string toString(AppointmentStatus status) {
    switch (status) {
        case AppointmentStatus::Completed: return "completed";
        case AppointmentStatus::Cancelled: return "cancelled";
        case AppointmentStatus::Scheduled:
        default: return "scheduled";
    }
}

bool parseStatus(const std::string& text, AppointmentStatus& out) {
    if (text == "scheduled") { out = AppointmentStatus::Scheduled; return true; }
    if (text == "completed") { out = AppointmentStatus::Completed; return true; }
    if (text == "cancelled") { out = AppointmentStatus::Cancelled; return true; }
    return false;
}

bool isValidDate(const std::string& date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') return false;
    const std::string year = date.substr(0, 4);
    const std::string month = date.substr(5, 2);
    const std::string day = date.substr(8, 2);
    if (!allDigits(year) || !allDigits(month) || !allDigits(day)) return false;

    const int y = std::stoi(year);
    const int m = std::stoi(month);
    const int d = std::stoi(day);
    if (y < 1900 || y > 2200 || m < 1 || m > 12) return false;
    return d >= 1 && d <= daysInMonth(y, m);
}

bool isValidTime(const std::string& time) {
    if (time.size() != 5 || time[2] != ':') return false;
    if (!allDigits(time.substr(0, 2)) || !allDigits(time.substr(3, 2))) return false;
    const int h = std::stoi(time.substr(0, 2));
    const int m = std::stoi(time.substr(3, 2));
    return h >= 0 && h <= 23 && m >= 0 && m <= 59;
}

/* ---- Patient ----------------------------------------------------------- */

Patient::Patient(int id, std::string name, int age, std::string phone, std::string diagnosis)
    : id_(id), name_(trimmed(name)), age_(age), phone_(trimmed(phone)), diagnosis_(trimmed(diagnosis)) {
    if (name_.empty()) throw std::invalid_argument("a patient needs a name");
    if (age_ < 0 || age_ > 130) throw std::invalid_argument("age must be between 0 and 130");
    if (diagnosis_.empty()) diagnosis_ = "not recorded";
}

void Patient::setPhone(std::string phone) {
    phone_ = trimmed(phone);
}

void Patient::setDiagnosis(std::string diagnosis) {
    diagnosis_ = trimmed(diagnosis);
    if (diagnosis_.empty()) diagnosis_ = "not recorded";
}

std::vector<std::string> Patient::toRow() const {
    return {std::to_string(id_), name_, std::to_string(age_), phone_, diagnosis_};
}

Patient Patient::fromRow(const std::vector<std::string>& row) {
    if (row.size() < 5) throw std::invalid_argument("a patient row needs 5 fields");
    return Patient(std::stoi(row[0]), row[1], std::stoi(row[2]), row[3], row[4]);
}

/* ---- Doctor ------------------------------------------------------------ */

Doctor::Doctor(int id, std::string name, std::string specialty)
    : id_(id), name_(trimmed(name)), specialty_(trimmed(specialty)) {
    if (name_.empty()) throw std::invalid_argument("a doctor needs a name");
    if (specialty_.empty()) specialty_ = "general";
}

std::vector<std::string> Doctor::toRow() const {
    return {std::to_string(id_), name_, specialty_};
}

Doctor Doctor::fromRow(const std::vector<std::string>& row) {
    if (row.size() < 3) throw std::invalid_argument("a doctor row needs 3 fields");
    return Doctor(std::stoi(row[0]), row[1], row[2]);
}

/* ---- Appointment ------------------------------------------------------- */

Appointment::Appointment(int id, int patientId, int doctorId, std::string date, std::string time,
                         std::string notes)
    : id_(id), patientId_(patientId), doctorId_(doctorId), date_(trimmed(date)),
      time_(trimmed(time)), notes_(trimmed(notes)) {
    if (!isValidDate(date_)) throw std::invalid_argument("date must be written YYYY-MM-DD");
    if (!isValidTime(time_)) throw std::invalid_argument("time must be written HH:MM");
}

std::vector<std::string> Appointment::toRow() const {
    return {std::to_string(id_), std::to_string(patientId_), std::to_string(doctorId_),
            date_, time_, toString(status_), notes_};
}

Appointment Appointment::fromRow(const std::vector<std::string>& row) {
    if (row.size() < 7) throw std::invalid_argument("an appointment row needs 7 fields");
    Appointment appointment(std::stoi(row[0]), std::stoi(row[1]), std::stoi(row[2]), row[3], row[4], row[6]);
    AppointmentStatus status = AppointmentStatus::Scheduled;
    if (!parseStatus(row[5], status)) throw std::invalid_argument("unknown appointment status: " + row[5]);
    if (status == AppointmentStatus::Completed) appointment.complete();
    else if (status == AppointmentStatus::Cancelled) appointment.cancel();
    return appointment;
}
