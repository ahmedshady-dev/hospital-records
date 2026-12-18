# Nour Clinic — patient records

A small clinic records system: patients, doctors and the appointments between
them. This repository holds two versions of the same idea.

- **`web/`** — the interface. Opens in any browser, on a phone as well as a
  laptop. This is the version to look at: https://ahmed-hospital.beacon.host
- **`cpp/`** — the original console program, written first, kept as it was. A
  terminal menu, C++17, three CSV files on disk.

## The browser version

Open `web/index.html` — or the live link above. No build step, no libraries, no
server: three files (`index.html`, `styles.css`, `app.js`) and the records kept
in the browser's own storage.

**Screens**

- **Overview** — how many are booked today, how many are still to come, the
  patient count, the next few visits, and the most recent patients.
- **Patients** — the full list, searchable by name, phone or record number.
  Adding a patient asks for a name and a phone; date of birth, sex and notes are
  optional. Opening a record shows their details and every visit they have had,
  and books a new one from there.
- **Doctors** — who works here, their specialty, room, days and hours, and how
  many appointments each one still has booked.
- **Appointments** — the book itself, filtered to upcoming, today, seen, or all.
  A visit can be marked seen or cancelled from its row.

**Rules it enforces**

- A patient needs a name of at least three letters and a phone number that looks
  like one.
- A new appointment needs a patient, a doctor, a real date and time, and a
  reason.
- A doctor cannot be booked twice at the same date and time. Cancelled
  appointments free the slot again, exactly as the C++ version does.

**Where the records live**

In this browser, under the key `nour-clinic-v1`. Nothing is sent anywhere, and
nothing is shared between two devices — the same trade the console program makes
with its CSV files, made visible in the sidebar note so nobody is surprised by
it. Clearing the site's data brings back the sample records.

## The console version

```bash
cd cpp
make
./hospital
```

It reads and writes `patients.csv`, `doctors.csv` and `appointments.csv` next to
the program. The menu covers adding, listing, finding, updating and deleting
patients and doctors, booking and cancelling appointments, the day's list, the
next few upcoming ones, and a short report of counts per doctor and average
patient age. The README in that folder goes through the rules and the file
format.

## Why both

The console program is where the data model was worked out: what a patient is,
what a doctor is, what an appointment needs to be valid, and which rules have to
hold no matter what the person at the keyboard types. The browser version keeps
that model and puts a real interface on it, because a records system nobody can
open on the front desk's phone is not much use.

## Files

```
web/index.html    the shell: sidebar, screens, the two dialogs
web/styles.css    the whole look, including the phone layout
web/app.js        storage, the four screens, the forms and their checks
cpp/              the original C++ console program and its Makefile
```
