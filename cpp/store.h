// store.h — the Hospital class: everything the program knows, in one place.
//
// Storage choices, and why:
//   std::vector<Patient>            keeps the records in one block of memory,
//                                   cheap to list and to walk in order
//   std::unordered_map<int, size_t> id -> position in the vector, so finding a
//                                   patient by id is O(1) instead of a scan
//   std::map<string, vector<size_t>> appointments grouped by date, which keeps
//                                   days in order for free
//   std::priority_queue             the next few appointments, cheapest-to-pop
//                                   first (earliest at the top)
//
// Everything is saved to three CSV files in one directory, and reloaded on
// start, so the program can be closed and opened again.

#pragma once

#include <cstddef>
#include <filesystem>
#include <map>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "models.h"

class Hospital {
public:
    struct Booking {
        bool ok = false;
        std::string message;
        int appointmentId = 0;
    };

    explicit Hospital(std::filesystem::path directory);

    const std::filesystem::path& directory() const { return directory_; }

    // Disk. load() tolerates missing files (a first run) and skips bad rows
    // instead of refusing to start.
    void load();
    void save() const;

    /* patients */
    Patient addPatient(const std::string& name, int age, const std::string& phone,
                       const std::string& diagnosis);
    bool removePatient(int id);                 // cancels their appointments too
    bool updatePatient(int id, const std::string& phone, const std::string& diagnosis);
    const Patient* findPatient(int id) const;
    std::vector<Patient> patients() const { return patients_; }
    std::vector<Patient> patientsByName() const;

    /* doctors */
    Doctor addDoctor(const std::string& name, const std::string& specialty);
    bool removeDoctor(int id);
    const Doctor* findDoctor(int id) const;
    std::vector<Doctor> doctors() const { return doctors_; }

    /* appointments */
    Booking book(int patientId, int doctorId, const std::string& date, const std::string& time,
                 const std::string& notes);
    bool cancelAppointment(int id);
    bool completeAppointment(int id);
    std::vector<Appointment> appointments() const { return appointments_; }
    std::vector<Appointment> appointmentsForDoctor(int doctorId) const;
    std::vector<Appointment> appointmentsForPatient(int patientId) const;
    std::vector<Appointment> appointmentsOn(const std::string& date) const;
    std::vector<Appointment> nextAppointments(std::size_t limit, const std::string& from) const;

    /* reports */
    std::vector<std::pair<std::string, int>> appointmentsPerDoctor() const;
    std::size_t countWithStatus(AppointmentStatus status) const;
    double averagePatientAge() const;

private:
    void rebuildPatientIndex();
    void rebuildDoctorIndex();
    void rebuildAppointmentIndex();
    int nextPatientId() const;
    int nextDoctorId() const;
    int nextAppointmentId() const;

    std::filesystem::path directory_;
    std::vector<Patient> patients_;
    std::vector<Doctor> doctors_;
    std::vector<Appointment> appointments_;

    std::unordered_map<int, std::size_t> patientIndex_;
    std::unordered_map<int, std::size_t> doctorIndex_;
    std::map<std::string, std::vector<std::size_t>> byDate_;
};
