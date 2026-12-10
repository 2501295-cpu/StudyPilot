StudyPilot - USER (student) program (separate from the admin program)
=======================================================================
Only STUDENT features live here: Database, tasks, courses, profile, priority queue, undo, reminders,
student e-mails, console mode, and the student website (frontend\).
The student server ALSO opens a private "admin link" (/internal/*) that only the Admin program can use
(key in link.cfg). There are no admin accounts or admin pages in this folder.

RUN
  1. build.bat        -> StudyPilot.exe
  2. run_web.bat      -> student site  http://localhost:8081/
     (StudyPilot.exe without --web = old console mode, student only)
  Start it from THIS folder (it keeps students.csv, tasks_*.csv ... here).
  Same Wi-Fi devices:  http://<this-PC-IP>:8081/

FOOTER CONTACT DETAILS: frontend\config.js  ->  contact { name, whatsapp, email }
STUDENT MESSAGES to the admin go to inbox.log and arrive live in the Admin program.

KEEP PRIVATE: frontend\config.js has the Gemini key (students can read it) - rotate it before sharing.
Change the KEY in link.cfg (and in the Admin folder's link.cfg) before real use.


FORGOT PASSWORD (e-mail OTP)  - NEW
====================================
  Login page -> "Forgot password?"
    1. type username + the e-mail used at registration
    2. a 6-digit OTP is e-mailed (valid 60 seconds, live countdown on screen)
    3. type the OTP (6 boxes; paste works)  -> when the timer ends the boxes lock and a
       "Resend OTP" button appears; Resend e-mails a brand-new OTP (the old one dies)
    4. choose a new password (8+ chars, upper, lower, number, symbol; must differ from the old one)
  Safety: 5 wrong tries kill the OTP, max 5 OTP e-mails per 15 min per account, OTP is stored hashed,
          all logged-in devices of that account are signed out after the reset, a "password changed" e-mail is sent.
  Uses the same Gmail settings as the other e-mails (EmailSender.cpp -> GMAIL_USER / GMAIL_APP_PASS).
  DEMO SAFETY NET: the OTP is also printed in the server console as  [OTP] username -> 123456
    so the demo still works if Gmail/internet fails.  For real use set SP_SHOW_OTP_IN_CONSOLE to 0 at the top of the
    forgot-password block (search for SP_SHOW_OTP_IN_CONSOLE).
  IMPORTANT: the old .exe was removed - run build.bat first so the new code is compiled.
