# Hospital records — a C++ console program

A small hospital management system that runs in a terminal: patients, doctors and
the appointments between them. Everything is kept in three CSV files on disk, so
closing the program does not lose anything.

Written as a second-year project to practise classes, data structures and file
storage.

## Stack

C++17, standard library only: no third-party libraries, no package manager, and
no build system beyond the small Makefile. Built and tested with g++ 11 on Linux.

The three CSV files it writes live in `data/`, which git ignores — the program
creates the folder on the first save, so a fresh clone starts empty.

## What it does

- **Patients** — add, list (by id or sorted by name), find by id, update the phone
  or the diagnosis, delete. Deleting a patient cancels their appointments.
- **Doctors** — add, list, delete.
- **Appointments** — book a patient with a doctor at a date and time, list every
  appointment, list one doctor's or one patient's, list a day, pull the next few
  upcoming ones, mark one completed, cancel one.
- **Rules that are actually enforced**
  - A date must be a real date: `2026-02-30` is refused, `2026-02-28` is not.
  - A time must be `HH:MM` on a 24-hour clock.
  - A doctor cannot be booked twice at the same date and time, and neither can a
    patient. Cancelled slots become free again.
  - An appointment cannot exist without both a patient and a doctor.
- **Reports** — appointments per doctor, counts by status, average patient age.

## Build and run

You need a C++17 compiler. With g++ or clang:

```bash
g++ -std=c++17 -Wall -Wextra -O2 src/*.cpp -o hospital
./hospital
```

Or with the included Makefile:

```bash
make          # builds ./hospital
make run      # builds and opens the menu
make demo     # builds and runs the scripted demo
```

Three ways to start it:

```bash
./hospital                  # menu, files in ./data
./hospital --data ./my-data # menu, files somewhere else
./hospital --demo           # build a sample hospital, save it, read it back
```

The demo is the quickest way to see it work without typing anything. It creates
four patients, three doctors and four appointments in `data/demo`, tries to
double-book a doctor and to book the 30th of February (both refused), marks one
appointment completed and one cancelled, prints the reports, saves, and then
reads the files back from disk to prove the data survived.

## Files

```
src/csv.h, csv.cpp            reading and writing one CSV line
src/models.h, models.cpp      Patient, Doctor, Appointment
src/store.h, store.cpp        Hospital: storage, indexes, booking rules, reports
src/main.cpp                  the menu and the demo
Makefile
data/                         created on first save
  patients.csv
  doctors.csv
  appointments.csv
```

The split is deliberate: `models` knows nothing about files or the screen,
`store` knows nothing about the screen, and `main` knows nothing about how the
data is stored. Each part can be changed or tested on its own.

## How it works

**Classes.** `Patient`, `Doctor` and `Appointment` each keep their own fields
private and expose them through getters, so a record cannot be left in a broken
state from outside. Their constructors reject bad data — an empty name, an age
outside 0–130, a date that is not on the calendar — and throw
`std::invalid_argument`, which `main` catches and turns into a readable message.

**Data structures.**

| Where | Structure | Why |
| --- | --- | --- |
| records | `std::vector<Patient>` | one block of memory, cheap to list and iterate |
| lookup by id | `std::unordered_map<int, size_t>` | id → position, so finding is O(1) instead of a scan |
| appointments by day | `std::map<std::string, std::vector<size_t>>` | keys stay in date order for free |
| next appointments | `std::priority_queue` | earliest appointment always on top |
| sorted listings | `std::sort` with a lambda | name order, time order, most appointments first |

Dates are stored as `YYYY-MM-DD`, which means plain string comparison puts them
in chronological order. That is why the "next appointments" heap can compare
`date + " " + time` strings instead of parsing anything.

**File storage.** Three CSV files with a header row. Fields that contain a comma
or a quote are quoted and their quotes doubled, so a name like
`Hassan, Mohamed` survives a round trip. `Hospital::load()` skips a row it cannot
parse and reports how many it skipped instead of refusing to start, and
`Hospital::save()` writes all three files each time.

## What it does not do

- No database, no concurrency, no encryption: three plain files in one folder.
- The menu is line-based, so it is not a graphical interface.
- No undo. Deleting a patient deletes their appointments immediately.
