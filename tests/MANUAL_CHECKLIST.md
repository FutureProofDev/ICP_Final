# Windows/manual acceptance record

Record Date, Windows/Visual Studio version, driver name/version, MySQL version, expected result, actual result and Pass/Fail. These checks have not been carried out in the preparation environment.

| Check | Expected result |
| --- | --- |
| Build Debug and Release x64 | Both compile/link with installed C++/CLI toolset |
| DSN connection test and startup | Connect to uarms_complete; no missing assembly/driver error |
| Wrong password and blank fields | No dashboard access; clear feedback |
| Admin CRUD for each management table | Create/read/edit/delete unreferenced data; linked records protected |
| Create person + student + student account | New account signs in and sees its own context |
| New password / blank password on edit | Reset works; blank retains old password |
| Deactivate another signed-in account | Its next protected service call is rejected |
| Student uses own/another student's reports | Own succeeds; another is denied (service checks cover direct calls) |
| Faculty loads own/another lecturer's class | Assigned succeeds; other is denied |
| Register into valid offering | Enrollment appears and remains after restart |
| Duplicate/outside-programme/closed/full registration | Rejected without partial registration |
| Change an ungraded offering / withdraw | Update/delete persists; wrong-role actions denied |
| Move or delete a graded enrollment | Rejected to preserve recorded academic history |
| Grade create/update/delete | Correct persisted grade or pending state; student cannot edit |
| Ama transcript on original seed | GPA 3.50, semester GPA 3.50, six passed credits, GHS 1500 balance |
| Original graduation list | Ama only; Second Class Upper (demo) |
| Transcript export / fees and graduating CSV | Readable files with correct selected student's/programme's data |
| Search / pagination / refresh | Correct filtered rows and 25-row pages; last-page message |
| Empty table or no selected enrollment | Informative feedback, no unhandled crash |
| Logout then login as a different role | Correct controls and permissions; previous private grids disposed |
| Restart after CRUD | MySQL data remains |
| Backup and clean restore on another setup | Records/accounts/reports reproduce; DSN and project run |

Optional independent SQL checks: install PyMySQL and run tests/verify_sql.py using a test database administrator login. It creates and drops only a uniquely named uarms_test_* database. It is not a replacement for compiled C++/CLI checks.
