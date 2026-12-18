#include "store.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <queue>
#include <stdexcept>

#include "csv.h"

namespace {

const char* kPatientFile = "patients.csv";
const char* kDoctorFile = "doctors.csv";
const char* kAppointmentFile = "appointments.csv";

std::vector<std::vector<std::string>> readRows(const std::filesystem::path& file) {
    std::vector<std::vector<std::string>> rows;
    std::ifstream in(file);
    if (!in) return rows;

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) continue;
        std::vector<std::string> fields = csv::parseLine(line);
        if (!fields.empty() && fields[0] == "id") continue;   // header row
        rows.push_back(std::move(fields));
    }
    return rows;
}

void writeRows(const std::filesystem::path& file, const std::string& header,
               const std::vector<std::vector<std::string>>& rows) {
    std::ofstream out(file, std::ios::trunc);
    if (!out) throw std::runtime_error("cannot write " + file.string());
    out << header << '\n';
    for (const auto& row : rows) out << csv::encodeLine(row) << '\n';
}

}  // namespace

Hospital::Hospital(std::filesystem::path directory) : directory_(std::move(directory)) {}

/* ---- ids --------------------------------------------------------------- */

int Hospital::nextPatientId() const {
    int highest = 0;
    for (const auto& patient : patients_) highest = std::max(highest, patient.id());
    return highest + 1;
}

int Hospital::nextDoctorId() const {
    int highest = 0;
    for (const auto& doctor : doctors_) highest = std::max(highest, doctor.id());
    return highest + 1;
}

int Hospital::nextAppointmentId() const {
    int highest = 0;
    for (const auto& appointment : appointments_) highest = std::max(highest, appointment.id());
    return highest + 1;
}

/* ---- indexes ----------------------------------------------------------- */

void Hospital::rebuildPatientIndex() {
    patientIndex_.clear();
    for (std::size_t i = 0; i < patients_.size(); ++i) patientIndex_[patients_[i].id()] = i;
}

void Hospital::rebuildDoctorIndex() {
    doctorIndex_.clear();
    for (std::size_t i = 0; i < doctors_.size(); ++i) doctorIndex_[doctors_[i].id()] = i;
}

void Hospital::rebuildAppointmentIndex() {
    byDate_.clear();
    for (std::size_t i = 0; i < appointments_.size(); ++i) {
        byDate_[appointments_[i].date()].push_back(i);
    }
}

/* ---- disk -------------------------------------------------------------- */

void Hospital::load() {
    std::error_code ignored;
    std::filesystem::create_directories(directory_, ignored);

    patients_.clear();
    doctors_.clear();
    appointments_.clear();

    std::size_t skipped = 0;

    for (const auto& row : readRows(directory_ / kPatientFile)) {
        try {
            patients_.push_back(Patient::fromRow(row));
        } catch (const std::exception&) {
            ++skipped;
        }
    }
    for (const auto& row : readRows(directory_ / kDoctorFile)) {
        try {
            doctors_.push_back(Doctor::fromRow(row));
        } catch (const std::exception&) {
            ++skipped;
        }
    }
    for (const auto& row : readRows(directory_ / kAppointmentFile)) {
        try {
            appointments_.push_back(Appointment::fromRow(row));
        } catch (const std::exception&) {
            ++skipped;
        }
    }

    rebuildPatientIndex();
    rebuildDoctorIndex();
    rebuildAppointmentIndex();

    if (skipped) {
        std::cerr << "warning: skipped " << skipped << " unreadable row(s) in " << directory_.string()
                  << '\n';
    }
}

void Hospital::save() const {
    std::error_code ignored;
    std::filesystem::create_directories(directory_, ignored);

    std::vector<std::vector<std::string>> patientRows;
    for (const auto& patient : patients_) patientRows.push_back(patient.toRow());
    writeRows(directory_ / kPatientFile, "id,name,age,phone,diagnosis", patientRows);

    std::vector<std::vector<std::string>> doctorRows;
    for (const auto& doctor : doctors_) doctorRows.push_back(doctor.toRow());
    writeRows(directory_ / kDoctorFile, "id,name,specialty", doctorRows);

    std::vector<std::vector<std::string>> appointmentRows;
    for (const auto& appointment : appointments_) appointmentRows.push_back(appointment.toRow());
    writeRows(directory_ / kAppointmentFile,
              "id,patientId,doctorId,date,time,status,notes", appointmentRows);
}

/* ---- patients ---------------------------------------------------------- */

Patient Hospital::addPatient(const std::string& name, int age, const std::string& phone,
                             const std::string& diagnosis) {
    Patient patient(nextPatientId(), name, age, phone, diagnosis);
    patients_.push_back(patient);
    patientIndex_[patient.id()] = patients_.size() - 1;
    return patient;
}

bool Hospital::removePatient(int id) {
    const auto found = patientIndex_.find(id);
    if (found == patientIndex_.end()) return false;

    patients_.erase(patients_.begin() + static_cast<std::ptrdiff_t>(found->second));

    // Their appointments cannot outlive them.
    appointments_.erase(std::remove_if(appointments_.begin(), appointments_.end(),
                                       [id](const Appointment& appointment) {
                                           return appointment.patientId() == id;
                                       }),
                        appointments_.end());

    rebuildPatientIndex();
    rebuildAppointmentIndex();
    return true;
}

bool Hospital::updatePatient(int id, const std::string& phone, const std::string& diagnosis) {
    const auto found = patientIndex_.find(id);
    if (found == patientIndex_.end()) return false;

    Patient& patient = patients_[found->second];
    if (!phone.empty()) patient.setPhone(phone);
    if (!diagnosis.empty()) patient.setDiagnosis(diagnosis);
    return true;
}

const Patient* Hospital::findPatient(int id) const {
    const auto found = patientIndex_.find(id);
    if (found == patientIndex_.end()) return nullptr;
    return &patients_[found->second];
}

std::vector<Patient> Hospital::patientsByName() const {
    std::vector<Patient> copy = patients_;
    std::sort(copy.begin(), copy.end(), [](const Patient& a, const Patient& b) {
        return a.name() < b.name();
    });
    return copy;
}

/* ---- doctors ----------------------------------------------------------- */

Doctor Hospital::addDoctor(const std::string& name, const std::string& specialty) {
    Doctor doctor(nextDoctorId(), name, specialty);
    doctors_.push_back(doctor);
    doctorIndex_[doctor.id()] = doctors_.size() - 1;
    return doctor;
}

bool Hospital::removeDoctor(int id) {
    const auto found = doctorIndex_.find(id);
    if (found == doctorIndex_.end()) return false;

    doctors_.erase(doctors_.begin() + static_cast<std::ptrdiff_t>(found->second));

    appointments_.erase(std::remove_if(appointments_.begin(), appointments_.end(),
                                       [id](const Appointment& appointment) {
                                           return appointment.doctorId() == id;
                                       }),
                        appointments_.end());

    rebuildDoctorIndex();
    rebuildAppointmentIndex();
    return true;
}

const Doctor* Hospital::findDoctor(int id) const {
    const auto found = doctorIndex_.find(id);
    if (found == doctorIndex_.end()) return nullptr;
    return &doctors_[found->second];
}

/* ---- appointments ------------------------------------------------------ */

Hospital::Booking Hospital::book(int patientId, int doctorId, const std::string& date,
                                 const std::string& time, const std::string& notes) {
    Booking result;

    if (!findPatient(patientId)) {
        result.message = "no patient with id " + std::to_string(patientId);
        return result;
    }
    if (!findDoctor(doctorId)) {
        result.message = "no doctor with id " + std::to_string(doctorId);
        return result;
    }

    Appointment appointment(nextAppointmentId(), patientId, doctorId, date, time, notes);

    // The same doctor cannot be in two places at once, and neither can the
    // patient. Cancelled slots are free again.
    for (const auto& existing : appointments_) {
        if (existing.status() == AppointmentStatus::Cancelled) continue;
        if (existing.date() != appointment.date() || existing.time() != appointment.time()) continue;
        if (existing.doctorId() == doctorId) {
            result.message = "doctor " + std::to_string(doctorId) + " is already booked at that time";
            return result;
        }
        if (existing.patientId() == patientId) {
            result.message = "patient " + std::to_string(patientId) + " is already booked at that time";
            return result;
        }
    }

    appointments_.push_back(appointment);
    byDate_[appointment.date()].push_back(appointments_.size() - 1);

    result.ok = true;
    result.message = "booked";
    result.appointmentId = appointment.id();
    return result;
}

bool Hospital::cancelAppointment(int id) {
    for (auto& appointment : appointments_) {
        if (appointment.id() != id) continue;
        if (appointment.status() == AppointmentStatus::Cancelled) return false;
        appointment.cancel();
        return true;
    }
    return false;
}

bool Hospital::completeAppointment(int id) {
    for (auto& appointment : appointments_) {
        if (appointment.id() != id) continue;
        if (appointment.status() != AppointmentStatus::Scheduled) return false;
        appointment.complete();
        return true;
    }
    return false;
}

std::vector<Appointment> Hospital::appointmentsForDoctor(int doctorId) const {
    std::vector<Appointment> out;
    for (const auto& appointment : appointments_) {
        if (appointment.doctorId() == doctorId) out.push_back(appointment);
    }
    std::sort(out.begin(), out.end(), [](const Appointment& a, const Appointment& b) {
        return a.when() < b.when();
    });
    return out;
}

std::vector<Appointment> Hospital::appointmentsForPatient(int patientId) const {
    std::vector<Appointment> out;
    for (const auto& appointment : appointments_) {
        if (appointment.patientId() == patientId) out.push_back(appointment);
    }
    std::sort(out.begin(), out.end(), [](const Appointment& a, const Appointment& b) {
        return a.when() < b.when();
    });
    return out;
}

std::vector<Appointment> Hospital::appointmentsOn(const std::string& date) const {
    std::vector<Appointment> out;
    const auto found = byDate_.find(date);
    if (found == byDate_.end()) return out;
    for (const std::size_t index : found->second) out.push_back(appointments_[index]);
    std::sort(out.begin(), out.end(), [](const Appointment& a, const Appointment& b) {
        return a.time() < b.time();
    });
    return out;
}

std::vector<Appointment> Hospital::nextAppointments(std::size_t limit,
                                                    const std::string& from) const {
    /* A min-heap on the appointment time: the earliest scheduled appointment
       is always at the top, so pulling the next few is cheap even when the
       list is long. */
    auto later = [this](std::size_t a, std::size_t b) {
        return appointments_[a].when() > appointments_[b].when();
    };
    std::priority_queue<std::size_t, std::vector<std::size_t>, decltype(later)> heap(later);

    for (std::size_t i = 0; i < appointments_.size(); ++i) {
        if (appointments_[i].status() != AppointmentStatus::Scheduled) continue;
        if (appointments_[i].date() < from) continue;
        heap.push(i);
    }

    std::vector<Appointment> out;
    while (!heap.empty() && out.size() < limit) {
        out.push_back(appointments_[heap.top()]);
        heap.pop();
    }
    return out;
}

/* ---- reports ----------------------------------------------------------- */

std::vector<std::pair<std::string, int>> Hospital::appointmentsPerDoctor() const {
    std::unordered_map<int, int> counts;
    for (const auto& appointment : appointments_) ++counts[appointment.doctorId()];

    std::vector<std::pair<std::string, int>> out;
    for (const auto& doctor : doctors_) {
        const auto found = counts.find(doctor.id());
        out.emplace_back(doctor.name() + " (" + doctor.specialty() + ")",
                         found == counts.end() ? 0 : found->second);
    }
    std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) {
        if (a.second != b.second) return a.second > b.second;
        return a.first < b.first;
    });
    return out;
}

std::size_t Hospital::countWithStatus(AppointmentStatus status) const {
    std::size_t count = 0;
    for (const auto& appointment : appointments_) {
        if (appointment.status() == status) ++count;
    }
    return count;
}

double Hospital::averagePatientAge() const {
    if (patients_.empty()) return 0.0;
    long total = 0;
    for (const auto& patient : patients_) total += patient.age();
    return static_cast<double>(total) / static_cast<double>(patients_.size());
}
