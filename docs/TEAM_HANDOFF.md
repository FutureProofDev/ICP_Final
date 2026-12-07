# Team handoff

## Natalie — interface

Read Forms.h in order: EditorForm → ReportForm → MainForm → LoginForm. Controls are created in constructors; event handlers call the service. Start by changing labels, spacing and navigation, then run each role's workflow. No SQL belongs in button handlers.

EditorForm obtains field metadata from Fields(table), and foreign-key options from Lookup(field). Save errors leave entered values available for correction. Manage records supports 25-row pages, first-field search, add/edit/delete and refresh. The other tabs handle registrations, assigned class lists, grades, reports and fees.

When adding a new field, coordinate its column name/type with Desmond and add its metadata/validation with Vlad. Do not copy the old in-memory DemoAcademicService into this project.

## Vlad — OOP and rules

Models.h defines the abstract Person base and derived role classes. Login creates the appropriate subclass; Session stores it through Person. Calling Role() dispatches to the derived implementation. Transcript owns a collection of Grade result objects and calculates credit-weighted GPA and nonduplicated passed credits.

AcademicService is the actual rule layer, not a placeholder. Begin with Require(), StudentId() and GradeAccess(). Require checks the current database account for active status and role before protected calls. Then read Login/SaveAccount, SaveRecord, SaveEnrollment, grade operations and reports.

Demonstration policy: every graded attempt counts toward GPA, pending results do not count in GPA, repeated passing credits count once per course, and graduation requires programme credits, minimum GPA, required-course passes and no pending enrollment results. Fees do not determine eligibility in this sample. Confirm the real policy before changing these methods/SQL.

## Desmond — database

Database.h owns the OdbcConnection, positional parameter binding, query/execute methods and transaction lifetime. The service uses @p0, @p1, etc.; Command() creates one '?' and parameter for each occurrence, including repeated parameters in an upsert. Keep bound parameter order intact.

Read schema → seed → application-user SQL. Each FK restricts deletion by default. Students/faculty/admin profiles share a persons row; accounts select a single role and require the corresponding profile. The grade_scale table is seeded as a policy table. Faculty manage actual grades through the grading workflow, not generic table CRUD.

Configure the x64 MySQL ODBC DSN and help the team verify database recreation. Use scripts/Backup-Database.ps1 after final changes; transfer the resulting backup alongside source and project files.

## Shared integration

Keep the supplied method signatures aligned across Forms.h and AcademicService.h. In this package the sample is already connected; each of you can study and modify your layer without inventing a separate API. Review shared main.cpp and project settings together.

Run scripts/Start-UARMS.ps1 -Check on the original fixture database first. Then perform the GUI checklist, fix any Windows-specific build/runtime issues and record actual outcomes. Each person explains and documents their own changes; this handoff does not assert that any team member has already done the work.
