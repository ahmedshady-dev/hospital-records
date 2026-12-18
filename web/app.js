/* =========================================================================
   Nour Clinic — the records system, in the browser.

   No server: everything is kept in this browser's localStorage, which is the
   same trade the original C++ program made with its CSV files — the data lives
   next to the program, and nothing is sent anywhere.

   Structure:
     1. Storage and the sample records
     2. Small helpers (dates, money-free formatting, DOM)
     3. The four screens
     4. The two dialogs (a form, and a patient's own page)
   ========================================================================= */

(function () {
    'use strict';

    /* 1. Storage ---------------------------------------------------------- */

    var KEY = 'nour-clinic-v1';

    var state = null;

    function today(offsetDays) {
        var date = new Date();
        date.setDate(date.getDate() + (offsetDays || 0));
        return date.toISOString().slice(0, 10);
    }

    function sampleRecords() {
        var patients = [
            { id: 1, ref: 'P-1001', name: 'Mona Abdel Rahman', phone: '01001234567', birth: '1988-04-12', gender: 'female', notes: 'Penicillin allergy.', createdAt: today(-320) },
            { id: 2, ref: 'P-1002', name: 'Youssef Kamal', phone: '01112223344', birth: '1975-11-02', gender: 'male', notes: 'Blood pressure checked monthly.', createdAt: today(-260) },
            { id: 3, ref: 'P-1003', name: 'Salma Fathy', phone: '01233445566', birth: '2001-06-23', gender: 'female', notes: '', createdAt: today(-180) },
            { id: 4, ref: 'P-1004', name: 'Ahmed Ibrahim', phone: '01099887766', birth: '1962-01-30', gender: 'male', notes: 'Diabetes, on metformin.', createdAt: today(-140) },
            { id: 5, ref: 'P-1005', name: 'Nour Adel', phone: '01555667788', birth: '1995-09-17', gender: 'female', notes: '', createdAt: today(-96) },
            { id: 6, ref: 'P-1006', name: 'Karim Mostafa', phone: '01066554433', birth: '2010-03-08', gender: 'male', notes: 'Comes with his mother.', createdAt: today(-58) },
            { id: 7, ref: 'P-1007', name: 'Hoda Samir', phone: '01277889900', birth: '1983-12-05', gender: 'female', notes: '', createdAt: today(-24) }
        ];

        var doctors = [
            { id: 1, name: 'Dr. Hala Mansour', specialty: 'Internal medicine', room: 'Room 2', days: 'Sun, Tue, Thu', hours: '10:00 – 16:00' },
            { id: 2, name: 'Dr. Sherif Nabil', specialty: 'Paediatrics', room: 'Room 4', days: 'Mon, Wed', hours: '12:00 – 18:00' },
            { id: 3, name: 'Dr. Yasmine Fouad', specialty: 'Dermatology', room: 'Room 1', days: 'Tue, Sat', hours: '11:00 – 15:00' },
            { id: 4, name: 'Dr. Omar Adel', specialty: 'Orthopaedics', room: 'Room 6', days: 'Sun, Wed', hours: '09:00 – 13:00' }
        ];

        var appointments = [
            { id: 1, patientId: 3, doctorId: 1, date: today(0), time: '10:30', reason: 'Recurring headache', status: 'booked', createdAt: today(-4) },
            { id: 2, patientId: 6, doctorId: 2, date: today(0), time: '12:15', reason: 'Vaccination', status: 'booked', createdAt: today(-9) },
            { id: 3, patientId: 2, doctorId: 1, date: today(0), time: '14:00', reason: 'Blood pressure review', status: 'booked', createdAt: today(-12) },
            { id: 4, patientId: 5, doctorId: 3, date: today(1), time: '11:20', reason: 'Skin rash', status: 'booked', createdAt: today(-2) },
            { id: 5, patientId: 4, doctorId: 1, date: today(2), time: '09:40', reason: 'Diabetes follow-up', status: 'booked', createdAt: today(-6) },
            { id: 6, patientId: 7, doctorId: 4, date: today(3), time: '10:00', reason: 'Knee pain', status: 'booked', createdAt: today(-1) },
            { id: 7, patientId: 1, doctorId: 1, date: today(-3), time: '13:00', reason: 'Chest infection', status: 'done', createdAt: today(-20) },
            { id: 8, patientId: 3, doctorId: 3, date: today(-6), time: '15:30', reason: 'Eczema', status: 'done', createdAt: today(-18) },
            { id: 9, patientId: 6, doctorId: 2, date: today(-8), time: '12:00', reason: 'Fever', status: 'cancelled', createdAt: today(-15) }
        ];

        return { patients: patients, doctors: doctors, appointments: appointments, nextPatient: 8, nextAppointment: 10, nextDoctor: 5 };
    }

    function load() {
        try {
            var stored = JSON.parse(localStorage.getItem(KEY) || 'null');
            if (stored && Array.isArray(stored.patients)) return stored;
        } catch (error) {
            /* a blocked or corrupt store falls back to the sample records */
        }
        return sampleRecords();
    }

    function save() {
        try {
            localStorage.setItem(KEY, JSON.stringify(state));
        } catch (error) {
            toast('This browser would not save the change.');
        }
    }

    state = load();


    /* 2. Helpers ---------------------------------------------------------- */

    function $(id) {
        return document.getElementById(id);
    }

    function el(tag, className, text) {
        var node = document.createElement(tag);
        if (className) node.className = className;
        if (text !== undefined && text !== null) node.textContent = String(text);
        return node;
    }

    function initials(name) {
        return name.replace(/^Dr\.\s*/, '').split(/\s+/).slice(0, 2).map(function (part) {
            return part.charAt(0).toUpperCase();
        }).join('');
    }

    var DAYS = ['Sun', 'Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat'];
    var MONTHS = ['Jan', 'Feb', 'Mar', 'Apr', 'May', 'Jun', 'Jul', 'Aug', 'Sep', 'Oct', 'Nov', 'Dec'];

    function prettyDate(iso) {
        var parts = iso.split('-').map(Number);
        var date = new Date(Date.UTC(parts[0], parts[1] - 1, parts[2]));
        var label = DAYS[date.getUTCDay()] + ' ' + date.getUTCDate() + ' ' + MONTHS[date.getUTCMonth()];
        if (iso === today(0)) return 'Today, ' + label.slice(4);
        if (iso === today(1)) return 'Tomorrow, ' + label.slice(4);
        return label;
    }

    function age(birth) {
        if (!birth) return '';
        var parts = birth.split('-').map(Number);
        var now = new Date();
        var years = now.getFullYear() - parts[0];
        var monthDiff = now.getMonth() + 1 - parts[1];
        if (monthDiff < 0 || (monthDiff === 0 && now.getDate() < parts[2])) years -= 1;
        return years + ' yrs';
    }

    function patientById(id) {
        return state.patients.find(function (patient) { return patient.id === id; }) || null;
    }

    function doctorById(id) {
        return state.doctors.find(function (doctor) { return doctor.id === id; }) || null;
    }

    function byDateTime(a, b) {
        return (a.date + a.time).localeCompare(b.date + b.time);
    }

    var toastTimer = null;
    function toast(message) {
        var node = $('toast');
        node.textContent = message;
        node.hidden = false;
        clearTimeout(toastTimer);
        toastTimer = setTimeout(function () { node.hidden = true; }, 2600);
    }

    function statusPill(status) {
        var labels = { booked: 'Booked', done: 'Seen', cancelled: 'Cancelled' };
        return el('span', 'pill pill-' + status, labels[status] || status);
    }

    function emptyRow(columns, message) {
        var row = el('tr');
        var cell = el('td', 'empty', message);
        cell.colSpan = columns;
        row.appendChild(cell);
        return row;
    }

    function buildTable(headings, rows) {
        var wrap = el('div', 'table-wrap');
        var table = el('table');

        var head = el('thead');
        var headRow = el('tr');
        headings.forEach(function (heading) {
            headRow.appendChild(el('th', null, heading));
        });
        head.appendChild(headRow);
        table.appendChild(head);

        var body = el('tbody');
        rows.forEach(function (row) { body.appendChild(row); });
        table.appendChild(body);

        wrap.appendChild(table);
        return wrap;
    }

    function personCell(name, sub) {
        var cell = el('td');
        var wrap = el('div', 'person');
        wrap.appendChild(el('span', 'avatar', initials(name)));
        var text = el('span', 'person-text');
        text.appendChild(el('strong', null, name));
        if (sub) text.appendChild(el('small', null, sub));
        wrap.appendChild(text);
        cell.appendChild(wrap);
        return cell;
    }


    /* 3. Screens ---------------------------------------------------------- */

    var SCREENS = {
        overview: { eyebrow: 'Overview', title: 'Today at the clinic' },
        patients: { eyebrow: 'Patients', title: 'Patient records' },
        doctors: { eyebrow: 'Doctors', title: 'Who works here' },
        appointments: { eyebrow: 'Appointments', title: 'The appointment book' }
    };

    var currentScreen = 'overview';
    var appointmentFilter = 'upcoming';
    var patientQuery = '';

    function show(screen) {
        currentScreen = screen;

        Object.keys(SCREENS).forEach(function (name) {
            $('screen-' + name).hidden = name !== screen;
        });

        $('screen-eyebrow').textContent = SCREENS[screen].eyebrow;
        $('screen-title').textContent = SCREENS[screen].title;

        document.querySelectorAll('[data-screen]').forEach(function (button) {
            button.classList.toggle('is-active', button.dataset.screen === screen);
        });

        render();
        window.scrollTo({ top: 0 });
    }

    function render() {
        if (currentScreen === 'overview') renderOverview();
        if (currentScreen === 'patients') renderPatients();
        if (currentScreen === 'doctors') renderDoctors();
        if (currentScreen === 'appointments') renderAppointments();
    }

    function renderOverview() {
        var todayDate = today(0);
        var todays = state.appointments.filter(function (visit) { return visit.date === todayDate && visit.status === 'booked'; });
        var upcoming = state.appointments.filter(function (visit) { return visit.status === 'booked' && visit.date >= todayDate; });
        var seen = state.appointments.filter(function (visit) { return visit.status === 'done'; });

        var stats = [
            { value: todays.length, label: 'Booked today' },
            { value: upcoming.length, label: 'Still to come' },
            { value: state.patients.length, label: 'Patients on file' },
            { value: state.doctors.length, label: 'Doctors' }
        ];

        var statsBox = $('stats');
        statsBox.innerHTML = '';
        stats.forEach(function (stat) {
            var box = el('div', 'stat');
            box.appendChild(el('div', 'stat-value', stat.value));
            box.appendChild(el('div', 'stat-label', stat.label));
            statsBox.appendChild(box);
        });

        var nextUp = upcoming.slice().sort(byDateTime).slice(0, 5);
        var list = $('next-up');
        list.innerHTML = '';
        if (nextUp.length === 0) {
            list.appendChild(el('p', 'empty', 'Nothing booked yet. Book an appointment from the appointments screen.'));
        } else {
            var rows = el('div', 'row-list');
            nextUp.forEach(function (visit) {
                var patient = patientById(visit.patientId);
                var doctor = doctorById(visit.doctorId);
                var row = el('div', 'row');
                row.appendChild(el('span', 'avatar', patient ? initials(patient.name) : '?'));
                var main = el('div', 'row-main');
                main.appendChild(el('div', 'row-title', patient ? patient.name : 'Unknown patient'));
                main.appendChild(el('div', 'row-sub', (doctor ? doctor.name + ' · ' + doctor.specialty : 'No doctor') + ' · ' + visit.reason));
                row.appendChild(main);
                row.appendChild(el('span', 'row-when', prettyDate(visit.date) + ' · ' + visit.time));
                rows.appendChild(row);
            });
            list.appendChild(rows);
        }

        var recent = state.patients.slice().sort(function (a, b) {
            return b.createdAt.localeCompare(a.createdAt);
        }).slice(0, 5);

        var recentBox = $('recent-patients');
        recentBox.innerHTML = '';
        var recentRows = el('div', 'row-list');
        recent.forEach(function (patient) {
            var visits = state.appointments.filter(function (visit) { return visit.patientId === patient.id; });
            var row = el('div', 'row');
            row.appendChild(el('span', 'avatar', initials(patient.name)));
            var main = el('div', 'row-main');
            main.appendChild(el('div', 'row-title', patient.name));
            main.appendChild(el('div', 'row-sub', patient.ref + ' · ' + age(patient.birth) + ' · ' + patient.phone));
            row.appendChild(main);
            row.appendChild(el('span', 'row-when', visits.length + (visits.length === 1 ? ' visit' : ' visits')));
            var open = el('button', 'button small ghost', 'Open');
            open.type = 'button';
            open.addEventListener('click', function () { openRecord(patient.id); });
            row.appendChild(open);
            recentRows.appendChild(row);
        });
        recentBox.appendChild(recentRows);
    }

    function renderPatients() {
        var query = patientQuery.trim().toLowerCase();
        var rows = state.patients.filter(function (patient) {
            if (!query) return true;
            return (patient.name + ' ' + patient.phone + ' ' + patient.ref).toLowerCase().indexOf(query) !== -1;
        }).sort(function (a, b) { return a.name.localeCompare(b.name); });

        var body = $('patients-table');
        body.innerHTML = '';

        if (rows.length === 0) {
            body.appendChild(buildTable(['Patient', 'Phone', 'Age', 'Visits', ''], [emptyRow(5, 'No patient matches "' + patientQuery + '".')]));
            return;
        }

        var tableRows = rows.map(function (patient) {
            var visits = state.appointments.filter(function (visit) { return visit.patientId === patient.id; });
            var next = visits.filter(function (visit) { return visit.status === 'booked' && visit.date >= today(0); }).sort(byDateTime)[0];

            var row = el('tr', 'is-clickable');
            row.appendChild(personCell(patient.name, patient.ref));
            row.appendChild(el('td', 'cell-mono', patient.phone));
            row.appendChild(el('td', 'cell-soft', age(patient.birth) || '—'));
            row.appendChild(el('td', 'cell-soft', next ? prettyDate(next.date) + ' · ' + next.time : visits.length + ' on file'));
            var actions = el('td', 'cell-actions');
            var open = el('button', 'button small ghost', 'Open record');
            open.type = 'button';
            open.addEventListener('click', function (event) {
                event.stopPropagation();
                openRecord(patient.id);
            });
            actions.appendChild(open);
            row.appendChild(actions);
            row.addEventListener('click', function () { openRecord(patient.id); });
            return row;
        });

        body.appendChild(buildTable(['Patient', 'Phone', 'Age', 'Next visit', ''], tableRows));
    }

    function renderDoctors() {
        var grid = $('doctor-grid');
        grid.innerHTML = '';

        state.doctors.forEach(function (doctor) {
            var booked = state.appointments.filter(function (visit) {
                return visit.doctorId === doctor.id && visit.status === 'booked' && visit.date >= today(0);
            }).length;

            var card = el('article', 'doctor-card');
            card.appendChild(el('div', 'doctor-name', doctor.name));
            card.appendChild(el('div', 'doctor-specialty', doctor.specialty));

            var meta = el('div', 'doctor-meta');
            meta.appendChild(el('span', null, doctor.room + ' · ' + doctor.hours));
            meta.appendChild(el('span', null, doctor.days));
            card.appendChild(meta);

            card.appendChild(el('div', 'doctor-count', booked + (booked === 1 ? ' appointment booked' : ' appointments booked')));
            grid.appendChild(card);
        });
    }

    function renderAppointments() {
        var todayDate = today(0);
        var rows = state.appointments.slice();

        if (appointmentFilter === 'upcoming') {
            rows = rows.filter(function (visit) { return visit.status === 'booked' && visit.date >= todayDate; });
        } else if (appointmentFilter === 'today') {
            rows = rows.filter(function (visit) { return visit.date === todayDate; });
        } else if (appointmentFilter === 'done') {
            rows = rows.filter(function (visit) { return visit.status === 'done'; });
        }

        rows.sort(function (a, b) {
            return appointmentFilter === 'done' ? byDateTime(b, a) : byDateTime(a, b);
        });

        var body = $('appointments-table');
        body.innerHTML = '';

        if (rows.length === 0) {
            body.appendChild(buildTable(['When', 'Patient', 'Doctor', 'Reason', 'Status', ''], [emptyRow(6, 'Nothing here yet.')]));
            return;
        }

        var tableRows = rows.map(function (visit) {
            var patient = patientById(visit.patientId);
            var doctor = doctorById(visit.doctorId);

            var row = el('tr');
            row.appendChild(el('td', 'cell-mono', prettyDate(visit.date) + ' · ' + visit.time));
            row.appendChild(personCell(patient ? patient.name : 'Unknown', patient ? patient.ref : ''));
            row.appendChild(el('td', 'cell-soft', doctor ? doctor.name : '—'));
            row.appendChild(el('td', 'cell-soft', visit.reason));
            var status = el('td');
            status.appendChild(statusPill(visit.status));
            row.appendChild(status);

            var actions = el('td', 'cell-actions');
            if (visit.status === 'booked') {
                var seen = el('button', 'button small ghost', 'Mark seen');
                seen.type = 'button';
                seen.addEventListener('click', function () {
                    visit.status = 'done';
                    save();
                    render();
                    toast('Marked as seen.');
                });
                actions.appendChild(seen);

                var cancel = el('button', 'button small ghost', 'Cancel');
                cancel.type = 'button';
                cancel.addEventListener('click', function () {
                    visit.status = 'cancelled';
                    save();
                    render();
                    toast('Appointment cancelled.');
                });
                actions.appendChild(cancel);
            }
            row.appendChild(actions);
            return row;
        });

        body.appendChild(buildTable(['When', 'Patient', 'Doctor', 'Reason', 'Status', ''], tableRows));
    }


    /* 4. Dialogs ---------------------------------------------------------- */

    var sheet = $('sheet');
    var sheetForm = $('sheet-form');
    var sheetBody = $('sheet-body');
    var sheetError = $('sheet-error');
    var sheetSubmit = null;

    /* fields: [{ name, label, type, value, options, required, placeholder, hint, wide }] */
    function openSheet(title, fields, submitLabel, onSubmit) {
        $('sheet-title').textContent = title;
        sheetBody.innerHTML = '';
        sheetError.hidden = true;
        $('sheet-save').textContent = submitLabel || 'Save';

        var pending = [];
        var group = null;

        fields.forEach(function (field, index) {
            if (field.rowStart || index === 0) {
                group = el('div', 'field-row');
                sheetBody.appendChild(group);
            }

            var wrapper = el('label', 'field');
            var label = el('span', null, field.label);
            if (field.hint) label.appendChild(el('em', 'hint', ' ' + field.hint));
            wrapper.appendChild(label);

            var input;
            if (field.type === 'select') {
                input = el('select');
                field.options.forEach(function (option) {
                    var node = el('option', null, option.label);
                    node.value = option.value;
                    if (option.value === field.value) node.selected = true;
                    input.appendChild(node);
                });
            } else if (field.type === 'textarea') {
                input = el('textarea');
                input.value = field.value || '';
            } else {
                input = el('input');
                input.type = field.type || 'text';
                input.value = field.value || '';
                if (field.placeholder) input.placeholder = field.placeholder;
            }

            input.name = field.name;
            wrapper.appendChild(input);
            group.appendChild(wrapper);
            pending.push(input);

            if (field.rowEnd) group = null;
        });

        sheetSubmit = function () {
            var values = {};
            pending.forEach(function (input) { values[input.name] = input.value.trim(); });
            var problem = onSubmit(values);
            if (problem) {
                sheetError.textContent = problem;
                sheetError.hidden = false;
                return;
            }
            sheet.close();
            save();
            render();
        };

        sheet.showModal();
        if (pending[0]) pending[0].focus();
    }

    sheetForm.addEventListener('submit', function (event) {
        event.preventDefault();
        if (sheetSubmit) sheetSubmit();
    });

    $('sheet-close').addEventListener('click', function () { sheet.close(); });
    $('sheet-cancel').addEventListener('click', function () { sheet.close(); });

    /* ---- the forms ---------------------------------------------------- */

    function newPatientForm() {
        openSheet('New patient', [
            { name: 'name', label: 'Full name', required: true, placeholder: 'Name as it should be read', rowStart: true },
            { name: 'phone', label: 'Phone', type: 'tel', required: true, placeholder: '01xxxxxxxxx', rowEnd: true },
            { name: 'birth', label: 'Date of birth', type: 'date', rowStart: true },
            { name: 'gender', label: 'Sex', type: 'select', value: 'female', options: [
                { value: 'female', label: 'Female' },
                { value: 'male', label: 'Male' }
            ], rowEnd: true },
            { name: 'notes', label: 'Notes', hint: 'allergies, ongoing conditions', type: 'textarea', rowStart: true, rowEnd: true }
        ], 'Save patient', function (values) {
            if (values.name.length < 3) return 'Please write the patient\'s full name.';
            if (!/^\+?[0-9][0-9 -]{7,18}$/.test(values.phone)) return 'That phone number does not look right.';

            state.patients.push({
                id: state.nextPatient,
                ref: 'P-' + (1000 + state.nextPatient),
                name: values.name,
                phone: values.phone,
                birth: values.birth,
                gender: values.gender,
                notes: values.notes,
                createdAt: today(0)
            });
            state.nextPatient += 1;
            toast('Patient added.');
        });
    }

    function newDoctorForm() {
        openSheet('New doctor', [
            { name: 'name', label: 'Name', required: true, placeholder: 'Dr. …', rowStart: true },
            { name: 'specialty', label: 'Specialty', required: true, placeholder: 'Internal medicine', rowEnd: true },
            { name: 'room', label: 'Room', placeholder: 'Room 3', rowStart: true },
            { name: 'hours', label: 'Hours', placeholder: '10:00 – 16:00', rowEnd: true },
            { name: 'days', label: 'Days', placeholder: 'Sun, Tue, Thu', rowStart: true, rowEnd: true }
        ], 'Save doctor', function (values) {
            if (values.name.length < 3) return 'Please write the doctor\'s name.';
            if (!values.specialty) return 'Please write a specialty.';

            state.doctors.push({
                id: state.nextDoctor,
                name: /^dr/i.test(values.name) ? values.name : 'Dr. ' + values.name,
                specialty: values.specialty,
                room: values.room || '—',
                days: values.days || 'By appointment',
                hours: values.hours || '—'
            });
            state.nextDoctor += 1;
            toast('Doctor added.');
        });
    }

    function newAppointmentForm() {
        if (state.patients.length === 0) {
            toast('Add a patient first.');
            return;
        }

        var patientOptions = state.patients.slice().sort(function (a, b) {
            return a.name.localeCompare(b.name);
        }).map(function (patient) {
            return { value: String(patient.id), label: patient.name + ' (' + patient.ref + ')' };
        });

        var doctorOptions = state.doctors.map(function (doctor) {
            return { value: String(doctor.id), label: doctor.name + ' · ' + doctor.specialty };
        });

        openSheet('Book an appointment', [
            { name: 'patientId', label: 'Patient', type: 'select', options: patientOptions, rowStart: true, rowEnd: true },
            { name: 'doctorId', label: 'Doctor', type: 'select', options: doctorOptions, rowStart: true, rowEnd: true },
            { name: 'date', label: 'Date', type: 'date', value: today(0), rowStart: true },
            { name: 'time', label: 'Time', type: 'time', value: '10:00', rowEnd: true },
            { name: 'reason', label: 'Reason', required: true, placeholder: 'What brings them in', rowStart: true, rowEnd: true }
        ], 'Book it', function (values) {
            if (!values.reason) return 'Please write why they are coming.';
            if (!values.date || !values.time) return 'Pick a date and a time.';

            var clash = state.appointments.some(function (visit) {
                return visit.status !== 'cancelled' &&
                    visit.doctorId === Number(values.doctorId) &&
                    visit.date === values.date &&
                    visit.time === values.time;
            });
            if (clash) return 'That doctor already has someone at that time.';

            state.appointments.push({
                id: state.nextAppointment,
                patientId: Number(values.patientId),
                doctorId: Number(values.doctorId),
                date: values.date,
                time: values.time,
                reason: values.reason,
                status: 'booked',
                createdAt: today(0)
            });
            state.nextAppointment += 1;
            toast('Appointment booked.');
        });
    }

    /* ---- a patient's own page ----------------------------------------- */

    var record = $('record');

    function openRecord(patientId) {
        var patient = patientById(patientId);
        if (!patient) return;

        $('record-title').textContent = patient.name;
        var body = $('record-body');
        body.innerHTML = '';

        var facts = el('dl', 'record-facts');
        [['Record', patient.ref], ['Phone', patient.phone], ['Born', patient.birth || '—'],
         ['Age', age(patient.birth) || '—'], ['Sex', patient.gender === 'male' ? 'Male' : 'Female'],
         ['On file since', prettyDate(patient.createdAt)]].forEach(function (pair) {
            var cell = el('div');
            cell.appendChild(el('dt', null, pair[0]));
            cell.appendChild(el('dd', null, pair[1]));
            facts.appendChild(cell);
        });
        body.appendChild(facts);

        if (patient.notes) {
            var notes = el('div');
            notes.appendChild(el('div', 'row-sub', 'Notes'));
            notes.appendChild(el('p', null, patient.notes));
            body.appendChild(notes);
        }

        var visits = state.appointments.filter(function (visit) { return visit.patientId === patient.id; }).sort(byDateTime);
        body.appendChild(el('h3', null, 'Visits'));

        if (visits.length === 0) {
            body.appendChild(el('p', 'empty', 'No visits recorded yet.'));
        } else {
            var list = el('div', 'row-list');
            visits.forEach(function (visit) {
                var doctor = doctorById(visit.doctorId);
                var row = el('div', 'row');
                var main = el('div', 'row-main');
                main.appendChild(el('div', 'row-title', prettyDate(visit.date) + ' · ' + visit.time));
                main.appendChild(el('div', 'row-sub', (doctor ? doctor.name : '—') + ' · ' + visit.reason));
                row.appendChild(main);
                row.appendChild(statusPill(visit.status));
                list.appendChild(row);
            });
            body.appendChild(list);
        }

        var book = el('button', 'button primary', 'Book a visit for them');
        book.type = 'button';
        book.addEventListener('click', function () {
            record.close();
            show('appointments');
            newAppointmentForm();
        });
        body.appendChild(book);

        record.showModal();
    }

    $('record-close').addEventListener('click', function () { record.close(); });


    /* Wiring -------------------------------------------------------------- */

    document.querySelectorAll('[data-screen]').forEach(function (button) {
        button.addEventListener('click', function () { show(button.dataset.screen); });
    });

    document.querySelectorAll('[data-goto]').forEach(function (button) {
        button.addEventListener('click', function () { show(button.dataset.goto); });
    });

    document.querySelectorAll('.segmented button').forEach(function (button) {
        button.addEventListener('click', function () {
            appointmentFilter = button.dataset.filter;
            document.querySelectorAll('.segmented button').forEach(function (other) {
                other.classList.toggle('is-active', other === button);
            });
            renderAppointments();
        });
    });

    $('patient-search').addEventListener('input', function (event) {
        patientQuery = event.target.value;
        renderPatients();
    });

    $('global-search').addEventListener('input', function (event) {
        patientQuery = event.target.value;
        if (currentScreen !== 'patients') show('patients');
        $('patient-search').value = patientQuery;
        renderPatients();
    });

    $('new-patient').addEventListener('click', newPatientForm);
    $('new-doctor').addEventListener('click', newDoctorForm);
    $('new-appointment').addEventListener('click', newAppointmentForm);

    show('overview');
})();
