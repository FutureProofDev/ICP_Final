# Screen guide

## Admin: create a new student who can log in

1. Manage records → persons → Add. Enter their name, unique email, phone, birth date (yyyy-MM-dd) and address. Save.
2. Manage records → students → Add. Select that person, enter a unique student number, choose a programme and admission year. Save.
3. Manage records → accounts → Add. Select the same person, a unique username, role student, active 1 and an initial password of at least 8 characters. Save.
4. Log out and sign in with the new application account.

Faculty/admin setup follows the same pattern: create a person, create the matching faculty/admin profile, then create the matching account. A person can have more than one subtype row, but has one account and that account selects one role.

Admin record selectors use names/labels rather than requiring you to type foreign-key IDs. IDs remain visible in record grids for debugging and report identification. Search matches the first editable field for the selected table (username for accounts); it is not an all-fields/global search. Clear the search and click Search to show all records again.

For account edits, leave password blank to keep the existing password. Enter a new password to reset it. Setting active to 0 blocks future protected calls from that account. Your signed-in admin cannot deactivate/delete itself or change its own admin role. Linked profiles and academic history are protected against deletion.

## Admin: academic setup

Create departments, programmes and courses; add programme_courses to define curricula and required courses. Create semesters with registration_open 1 or 0, then offerings linking a course, semester, lecturer and capacity. In this sample a course has at most one offering per semester. Edit classifications to change demonstration GPA thresholds; grade_scale is supplied by SQL and should match the agreed policy.

Course credits cannot change after the course has been offered. An offering with enrollments cannot change its course/semester, and its capacity cannot drop below enrollment. A student's programme cannot change after enrollment history without a separate transfer design.

## Registration

Admin selects a student on Registration and grades. Student accounts automatically use themselves. Choose an offering and click Register, then Load registrations.

To update an ungraded registration, load/select its enrollment row, change the offering drop-down and click Change offering. To delete it, use Withdraw. Both source and target registration periods must be open for a change. A stored grade prevents changing/deleting the enrollment. After selecting a different student, load that student's registrations before acting on a row.

## Faculty grades

Faculty see their assigned offerings. Select one and click Class list. Select an enrollment, choose a grade and click Save grade; the same button updates an existing grade. Delete grade removes the stored grade, making the result pending. Admin can use the same class-list/grade controls. Students cannot open these editing controls, and the service independently rejects grade modification by a student or an unassigned lecturer.

## Reports and fees

Admin reports use the student selected on Registration and grades. Student reports always use their own ID. Transcript opens a read-only text report with semester/course results, cumulative and semester GPA, passed credits and fee balance. Export text saves a .txt file.

Fees displays the selected student's charges/payments. Admin manages fee records from Manage records → fees; amounts are positive and kind determines charge/payment. The transcript's balance is total charges minus payments.

Admin chooses a programme and loads Graduating list to see qualifying names, GPA, earned credits and classification. Export CSV saves the current fees or graduating-list grid. All exported academic labels/policies are demonstrations until the team confirms the official rules.
