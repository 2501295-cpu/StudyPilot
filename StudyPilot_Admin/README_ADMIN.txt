StudyPilot - ADMIN program (separate from the student program)
================================================================
Only ADMIN features live here:
  AdminServer.cpp/.h   admin web server + admin logins + socket LINK to the student program
  AdminMailer.cpp/.h   admin e-mails (Gmail settings inside: GMAIL_USER / GMAIL_APP_PASS)
  AdminMain.cpp        starts it (default port 8080;  StudyPilotAdmin.exe 9000 = other port)
  frontend\            the admin website only
  link.cfg             how to reach the student program (host, port, shared KEY)

RUN
  1. build.bat      (MinGW g++ -> StudyPilotAdmin.exe)
  2. Start the STUDENT program too (StudyPilot_User\run_web.bat)
  3. run_admin.bat  -> http://localhost:8080/    (admins: the accounts in isAdminCred() in AdminServer.cpp)
The two programs can start in any order; the link reconnects by itself (badge on the top bar shows it).

THE LINK (socket programming)
  * Admin program = TCP client of the student program (host/port from link.cfg).
  * Requests : GET/POST /internal/...  carrying header  X-Link-Key  (must equal key in StudyPilot_User\link.cfg)
  * Live     : one long-lived connection to /internal/events; every student action is pushed to the admin instantly.
  * Different PCs? Put the student PC's IP in link.cfg (host=192.168.x.x) and allow its port in the firewall.
  * CHANGE the key in BOTH link.cfg files before real use.

ADMIN CAN
  * see live feed: logins, registrations, courses, tasks, completed, profiles, student messages, e-mails
  * open any student: full dashboard (profile, courses, tasks, stats, top priority, undo stack)
  * DO student features for that student: add course, add task, complete/delete task, undo delete,
    edit profile, e-mail the priority list to the student
  * message one/all students live; send e-mail (type name / username / e-mail / ALL); read student messages
  * delete a student / all students
