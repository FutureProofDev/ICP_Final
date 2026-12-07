# Verification status

Prepared 6 December 2026.

Executed here: tests/verify_sql.py against MariaDB 11.8.9 using InnoDB. The script imported all 16 schema tables and demonstration data, verified the five seeded PBKDF2 hashes, executed the actual graduation SQL extracted from AcademicService.h, checked GPA/classification/fees and invalid-data constraints, exercised rollback and concurrent capacity locking, and tested paging with 10,004 students. See SQL_Checks.txt for actual output. Temporary test databases were removed.

Source/project review: include paths, project XML, declared handler names, parameter tokens and demo fixture expectations reviewed. Bound @pN parameters are converted to positional ODBC markers, including repeated tokens. No MySql.Data.dll dependency remains.

NOT executed here: MSVC C++/CLI compilation/linking; .NET Framework runtime; MySQL Connector/ODBC; Windows Forms interactions; scripts under Windows; compiled ServiceChecks; backup/restore through Windows MySQL tools. The workspace is Linux and does not contain MSVC or .NET Framework. MariaDB SQL checks are useful compatibility evidence, not proof of identical MySQL/ODBC behavior.

Run scripts/Start-UARMS.ps1 -Check and tests/MANUAL_CHECKLIST.md in the team's Windows environment. Record observed results. Fix Windows-specific build/runtime issues before submission.
