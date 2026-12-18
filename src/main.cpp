// main.cpp — the console front end.
//
// This file does only three things: read what the user types, call the
// Hospital class, and print the answer. All the storage and the rules live in
// store.cpp and models.cpp, which is what keeps this file short enough to read
// in one go.
//
//   ./hospital                open the menu, working in ./data
//   ./hospital --data ./x     use another folder for the files
//   ./hospital --demo         build a sample hospital and show what it does
//
// Built with: g++ -std=c++17 -Wall -Wextra -O2 src/*.cpp -o hospital

#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

#include "models.h"
#include "store.h"

namespace {

/* ---- small input helpers ----------------------------------------------- */

std::string ask(const std::string& label) {
    std::cout << label;
    std::string line;
    if (!std::getline(std::cin, line)) {
        std::cout << '\n';
        std::exit(0);
    }
    return line;
}

int askInt(const std::string& label, int low, int high) {
    for (;;) {
        const std::string line = ask(label);
        try {
            const int value = std::stoi(line);
            if (value >= low && value <= high) return value;
        } catch (const std::exception&) {
            /* not a number: ask again */
        }
        std::cout << "  please type a number between " << low << " and " << high << "\n";
    }
}

std::string pad(const std::string& text, std::size_t width) {
    if (text.size() >= width) return text;
    return text + std::string(width - text.size(), ' ');
}

std::string today() {
    const std::time_t now = std::time(nullptr);
    std::tm local{};
#if defined(_WIN32)
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char buffer[11] = {};
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", &local);
    return buffer;
}

/* ---- printing ---------------------------------------------------------- */

void printPatient(const Patient& patient) {
    std::cout << "  " << pad(std::to_string(patient.id()), 4) << pad(patient.name(), 26)
              << pad(std::to_string(patient.age()), 5) << pad(patient.phone(), 16)
              << patient.diagnosis() << '\n';
}

void printPatientHeader() {
    std::cout << "  " << pad("id", 4) << pad("name", 26) << pad("age", 5) << pad("phone", 16)
              << "diagnosis\n";
}

void printDoctorHeader() {
    std::cout << "  " << pad("id", 4) << pad("name", 26) << "specialty\n";
}

void printAppointment(const Hospital& hospital, const Appointment& appointment) {
    const Patient* patient = hospital.findPatient(appointment.patientId());
    const Doctor* doctor = hospital.findDoctor(appointment.doctorId());

    std::cout << "  " << pad(std::to_string(appointment.id()), 4) << pad(appointment.date(), 12)
              << pad(appointment.time(), 7) << pad(patient ? patient->name() : "(gone)", 26)
              << pad(doctor ? doctor->name() : "(gone)", 22) << pad(toString(appointment.status()), 11)
              << appointment.notes() << '\n';
}

void printAppointmentHeader() {
    std::cout << "  " << pad("id", 4) << pad("date", 12) << pad("time", 7) << pad("patient", 26)
              << pad("doctor", 22) << pad("status", 11) << "notes\n";
}

void printSummary(const Hospital& hospital) {
    std::cout << "  patients " << hospital.patients().size() << ", doctors "
              << hospital.doctors().size() << ", appointments " << hospital.appointments().size()
              << " (" << hospital.countWithStatus(AppointmentStatus::Scheduled) << " scheduled, "
              << hospital.countWithStatus(AppointmentStatus::Completed) << " completed, "
              << hospital.countWithStatus(AppointmentStatus::Cancelled) << " cancelled)\n";
}

/* ---- menus ------------------------------------------------------------- */

void patientMenu(Hospital& hospital) {
    for (;;) {
        std::cout << "\nPatients\n"
                     "  1) list all\n"
                     "  2) list sorted by name\n"
                     "  3) add\n"
                     "  4) find by id\n"
                     "  5) update phone or diagnosis\n"
                     "  6) delete\n"
                     "  0) back\n";
        switch (askInt("  > ", 0, 6)) {
            case 1: {
                printPatientHeader();
                for (const auto& patient : hospital.patients()) printPatient(patient);
                break;
            }
            case 2: {
                printPatientHeader();
                for (const auto& patient : hospital.patientsByName()) printPatient(patient);
                break;
            }
            case 3: {
                const std::string name = ask("  name: ");
                const int age = askInt("  age: ", 0, 130);
                const std::string phone = ask("  phone: ");
                const std::string diagnosis = ask("  diagnosis (blank if unknown): ");
                try {
                    const Patient patient = hospital.addPatient(name, age, phone, diagnosis);
                    std::cout << "  added patient " << patient.id() << '\n';
                } catch (const std::exception& error) {
                    std::cout << "  not added: " << error.what() << '\n';
                }
                break;
            }
            case 4: {
                const int id = askInt("  id: ", 0, std::numeric_limits<int>::max());
                const Patient* patient = hospital.findPatient(id);
                if (!patient) {
                    std::cout << "  no patient with id " << id << '\n';
                    break;
                }
                printPatientHeader();
                printPatient(*patient);
                break;
            }
            case 5: {
                const int id = askInt("  id: ", 0, std::numeric_limits<int>::max());
                if (!hospital.findPatient(id)) {
                    std::cout << "  no patient with id " << id << '\n';
                    break;
                }
                const std::string phone = ask("  new phone (blank to keep): ");
                const std::string diagnosis = ask("  new diagnosis (blank to keep): ");
                /* findPatient hands back a const pointer, so the edit goes
                   through a small copy-and-replace path instead. */
                hospital.updatePatient(id, phone, diagnosis);
                std::cout << "  updated\n";
                break;
            }
            case 6: {
                const int id = askInt("  id: ", 0, std::numeric_limits<int>::max());
                std::cout << (hospital.removePatient(id) ? "  removed\n" : "  no such patient\n");
                break;
            }
            default:
                return;
        }
    }
}

void doctorMenu(Hospital& hospital) {
    for (;;) {
        std::cout << "\nDoctors\n"
                     "  1) list\n"
                     "  2) add\n"
                     "  3) delete\n"
                     "  0) back\n";
        switch (askInt("  > ", 0, 3)) {
            case 1: {
                printDoctorHeader();
                for (const auto& doctor : hospital.doctors()) {
                    std::cout << "  " << pad(std::to_string(doctor.id()), 4) << pad(doctor.name(), 26)
                              << doctor.specialty() << '\n';
                }
                break;
            }
            case 2: {
                const std::string name = ask("  name: ");
                const std::string specialty = ask("  specialty: ");
                try {
                    const Doctor doctor = hospital.addDoctor(name, specialty);
                    std::cout << "  added doctor " << doctor.id() << '\n';
                } catch (const std::exception& error) {
                    std::cout << "  not added: " << error.what() << '\n';
                }
                break;
            }
            case 3: {
                const int id = askInt("  id: ", 0, std::numeric_limits<int>::max());
                std::cout << (hospital.removeDoctor(id) ? "  removed\n" : "  no such doctor\n");
                break;
            }
            default:
                return;
        }
    }
}

void appointmentMenu(Hospital& hospital) {
    for (;;) {
        std::cout << "\nAppointments\n"
                     "  1) list all\n"
                     "  2) book\n"
                     "  3) list for a doctor\n"
                     "  4) list for a patient\n"
                     "  5) list for a date\n"
                     "  6) the next few\n"
                     "  7) mark completed\n"
                     "  8) cancel\n"
                     "  0) back\n";
        switch (askInt("  > ", 0, 8)) {
            case 1: {
                printAppointmentHeader();
                for (const auto& appointment : hospital.appointments()) {
                    printAppointment(hospital, appointment);
                }
                break;
            }
            case 2: {
                const int patientId = askInt("  patient id: ", 0, std::numeric_limits<int>::max());
                const int doctorId = askInt("  doctor id: ", 0, std::numeric_limits<int>::max());
                const std::string date = ask("  date (YYYY-MM-DD): ");
                const std::string time = ask("  time (HH:MM): ");
                const std::string notes = ask("  notes (blank if none): ");
                try {
                    const Hospital::Booking booking =
                        hospital.book(patientId, doctorId, date, time, notes);
                    if (booking.ok) {
                        std::cout << "  booked appointment " << booking.appointmentId << '\n';
                    } else {
                        std::cout << "  not booked: " << booking.message << '\n';
                    }
                } catch (const std::exception& error) {
                    std::cout << "  not booked: " << error.what() << '\n';
                }
                break;
            }
            case 3: {
                const int id = askInt("  doctor id: ", 0, std::numeric_limits<int>::max());
                printAppointmentHeader();
                for (const auto& appointment : hospital.appointmentsForDoctor(id)) {
                    printAppointment(hospital, appointment);
                }
                break;
            }
            case 4: {
                const int id = askInt("  patient id: ", 0, std::numeric_limits<int>::max());
                printAppointmentHeader();
                for (const auto& appointment : hospital.appointmentsForPatient(id)) {
                    printAppointment(hospital, appointment);
                }
                break;
            }
            case 5: {
                const std::string date = ask("  date (YYYY-MM-DD): ");
                if (!isValidDate(date)) {
                    std::cout << "  that is not a date\n";
                    break;
                }
                printAppointmentHeader();
                for (const auto& appointment : hospital.appointmentsOn(date)) {
                    printAppointment(hospital, appointment);
                }
                break;
            }
            case 6: {
                const int count = askInt("  how many: ", 1, 100);
                printAppointmentHeader();
                for (const auto& appointment :
                     hospital.nextAppointments(static_cast<std::size_t>(count), today())) {
                    printAppointment(hospital, appointment);
                }
                break;
            }
            case 7: {
                const int id = askInt("  id: ", 0, std::numeric_limits<int>::max());
                std::cout << (hospital.completeAppointment(id) ? "  completed\n" : "  cannot complete that\n");
                break;
            }
            case 8: {
                const int id = askInt("  id: ", 0, std::numeric_limits<int>::max());
                std::cout << (hospital.cancelAppointment(id) ? "  cancelled\n" : "  cannot cancel that\n");
                break;
            }
            default:
                return;
        }
    }
}

void reportMenu(Hospital& hospital) {
    for (;;) {
        std::cout << "\nReports\n"
                     "  1) appointments per doctor\n"
                     "  2) summary\n"
                     "  0) back\n";
        switch (askInt("  > ", 0, 2)) {
            case 1: {
                for (const auto& row : hospital.appointmentsPerDoctor()) {
                    std::cout << "  " << pad(row.first, 40) << row.second << '\n';
                }
                break;
            }
            case 2: {
                printSummary(hospital);
                std::cout << "  average patient age " << std::fixed << std::setprecision(1)
                          << hospital.averagePatientAge() << '\n';
                break;
            }
            default:
                return;
        }
    }
}

int runMenu(Hospital& hospital) {
    std::cout << "Hospital records\n"
              << "files in: " << std::filesystem::absolute(hospital.directory()).string() << '\n';
    printSummary(hospital);

    for (;;) {
        std::cout << "\n1) patients\n"
                     "2) doctors\n"
                     "3) appointments\n"
                     "4) reports\n"
                     "5) save now\n"
                     "0) save and exit\n";
        switch (askInt("> ", 0, 5)) {
            case 1: patientMenu(hospital); break;
            case 2: doctorMenu(hospital); break;
            case 3: appointmentMenu(hospital); break;
            case 4: reportMenu(hospital); break;
            case 5:
                hospital.save();
                std::cout << "saved\n";
                break;
            default:
                hospital.save();
                std::cout << "saved to " << std::filesystem::absolute(hospital.directory()).string()
                          << '\n';
                return 0;
        }
    }
}

/* ---- demo -------------------------------------------------------------- */

int runDemo(Hospital& hospital) {
    std::cout << "Demo: building a small hospital, saving it, and reading it back.\n";
    std::cout << "Files go to " << hospital.directory().string() << "\n\n";

    const Doctor salma = hospital.addDoctor("Dr. Salma Fahmy", "cardiology");
    const Doctor youssef = hospital.addDoctor("Dr. Youssef Adel", "orthopaedics");
    const Doctor mariam = hospital.addDoctor("Dr. Mariam Nabil", "paediatrics");

    const Patient hassan = hospital.addPatient("Hassan Abdel-Rahman", 54, "01001234567", "hypertension");
    const Patient nour = hospital.addPatient("Nour El-Sayed", 31, "01122334455", "migraine");
    const Patient mona = hospital.addPatient("Mona Abdel Aziz", 8, "01233445566", "tonsillitis");
    const Patient karim = hospital.addPatient("Karim Fouad", 67, "01099887766", "arrhythmia");

    std::cout << "Added " << hospital.patients().size() << " patients and " << hospital.doctors().size()
              << " doctors.\n";

    struct Slot {
        int patientId;
        int doctorId;
        const char* date;
        const char* time;
        const char* notes;
    };
    const Slot slots[] = {
        {karim.id(), salma.id(), "2026-12-20", "10:30", "follow-up, ECG"},
        {hassan.id(), salma.id(), "2026-12-20", "11:15", "blood pressure check"},
        {mona.id(), mariam.id(), "2026-12-21", "09:00", "sore throat, 3 days"},
        {nour.id(), youssef.id(), "2026-12-19", "16:45", "knee pain after running"},
    };
    for (const auto& slot : slots) {
        const Hospital::Booking booking =
            hospital.book(slot.patientId, slot.doctorId, slot.date, slot.time, slot.notes);
        std::cout << "  book " << slot.date << ' ' << slot.time << " -> "
                  << (booking.ok ? "appointment " + std::to_string(booking.appointmentId)
                                 : booking.message)
                  << '\n';
    }

    std::cout << "\nTrying to double-book the same doctor at 10:30:\n  ";
    const Hospital::Booking clash = hospital.book(hassan.id(), salma.id(), "2026-12-20", "10:30", "");
    std::cout << (clash.ok ? "booked (that would be a bug)" : clash.message) << "\n";

    std::cout << "\nTrying a date that does not exist:\n  ";
    try {
        hospital.book(hassan.id(), salma.id(), "2026-02-30", "12:00", "");
        std::cout << "booked (that would be a bug)\n";
    } catch (const std::exception& error) {
        std::cout << error.what() << '\n';
    }

    std::cout << "\nAll patients, by id:\n";
    printPatientHeader();
    for (const auto& patient : hospital.patients()) printPatient(patient);

    std::cout << "\nAll patients, sorted by name:\n";
    printPatientHeader();
    for (const auto& patient : hospital.patientsByName()) printPatient(patient);

    std::cout << "\nEvery appointment:\n";
    printAppointmentHeader();
    for (const auto& appointment : hospital.appointments()) printAppointment(hospital, appointment);

    std::cout << "\nNext three from 2026-12-01:\n";
    printAppointmentHeader();
    for (const auto& appointment : hospital.nextAppointments(3, "2026-12-01")) {
        printAppointment(hospital, appointment);
    }

    hospital.completeAppointment(1);
    hospital.cancelAppointment(4);
    std::cout << "\nAppointment 1 marked completed, appointment 4 cancelled.\n";

    std::cout << "\nAppointments per doctor:\n";
    for (const auto& row : hospital.appointmentsPerDoctor()) {
        std::cout << "  " << pad(row.first, 40) << row.second << '\n';
    }

    hospital.save();
    std::cout << "\nSaved.\n";

    Hospital reloaded(hospital.directory());
    reloaded.load();
    std::cout << "Read back from disk: ";
    printSummary(reloaded);

    const Patient* found = reloaded.findPatient(hassan.id());
    std::cout << "Lookup by id " << hassan.id() << ": "
              << (found ? found->name() + ", " + found->diagnosis() : "not found") << '\n';

    std::cout << "\nDone. Run ./hospital --data " << hospital.directory().string()
              << " to open this data in the menu.\n";
    return 0;
}

void printUsage() {
    std::cout << "Hospital records\n"
                 "\n"
                 "  ./hospital                 open the menu (files in ./data)\n"
                 "  ./hospital --data DIR      keep the files in DIR instead\n"
                 "  ./hospital --demo          build a sample hospital and show it working\n"
                 "  ./hospital --help          this text\n";
}

}  // namespace

int main(int argc, char** argv) {
    std::filesystem::path dataDirectory = "data";
    bool demo = false;

    for (int i = 1; i < argc; ++i) {
        const std::string argument = argv[i];
        if (argument == "--demo") {
            demo = true;
        } else if (argument == "--data" && i + 1 < argc) {
            dataDirectory = argv[++i];
        } else if (argument == "--help" || argument == "-h") {
            printUsage();
            return 0;
        } else {
            std::cerr << "unknown argument: " << argument << "\n\n";
            printUsage();
            return 2;
        }
    }

    if (demo) {
        /* A throwaway folder, so a demo never writes over real records. */
        dataDirectory /= "demo";
        std::error_code ignored;
        std::filesystem::remove_all(dataDirectory, ignored);
    }

    Hospital hospital(dataDirectory);
    hospital.load();
    return demo ? runDemo(hospital) : runMenu(hospital);
}
