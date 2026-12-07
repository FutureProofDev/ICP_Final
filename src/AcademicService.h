#pragma once
#include "Database.h"
#include "Models.h"
using namespace System::Security::Cryptography;
using namespace System::Text;
using namespace System::Globalization;
namespace UARMS {
public ref class AcademicService {
  private:
    Database ^ db;
    Session ^ session;
    Dictionary<String ^, array<String ^> ^> ^ fields;
    void Require(String ^ role) {
        if (session == nullptr)
            throw gcnew UnauthorizedAccessException("Please log in.");
        DataTable^ live = db->Query("SELECT person_id,role,active FROM accounts WHERE id=@p0",
                                   gcnew array<Object^>{session->AccountId});
        if (live->Rows->Count != 1 || Convert::ToInt32(live->Rows[0]["active"]) != 1 ||
            Convert::ToInt32(live->Rows[0]["person_id"]) != session->Profile->Id ||
            Convert::ToString(live->Rows[0]["role"]) != session->Profile->Role()) {
            session = nullptr;
            throw gcnew UnauthorizedAccessException("Your account changed. Please sign in again.");
        }
        if (role != "" && session->Profile->Role() != role)
            throw gcnew UnauthorizedAccessException("This operation requires " + role + " access.");
    }
    int StudentId(int requested) {
        Require("");
        if (session->Profile->Role() == "faculty")
            throw gcnew UnauthorizedAccessException("Faculty cannot open private student reports.");
        if (session->Profile->Role() == "student") {
            int own = safe_cast<Student ^>(session->Profile)->StudentId;
            if (requested != 0 && requested != own)
                throw gcnew UnauthorizedAccessException("You can access only your own records.");
            return own;
        }
        if (requested <= 0)
            throw gcnew ArgumentException("Select a student.");
        return requested;
    }
    void GradeAccess(int enrollment) {
        Require("");
        if (session->Profile->Role() == "student")
            throw gcnew UnauthorizedAccessException("Students cannot modify grades.");
        DataTable ^ t = db->Query("SELECT o.faculty_id FROM enrollments e JOIN offerings o ON "
                                  "o.id=e.offering_id WHERE e.id=@p0 FOR UPDATE",
                                  gcnew array<Object ^>{enrollment});
        if (t->Rows->Count == 0)
            throw gcnew ArgumentException("Enrollment not found.");
        if (session->Profile->Role() == "faculty" &&
            Convert::ToInt32(t->Rows[0][0]) != safe_cast<Faculty ^>(session->Profile)->FacultyId)
            throw gcnew UnauthorizedAccessException("This course is not assigned to you.");
    }

  public:
    AcademicService(Database ^ database) {
        db = database;
        fields = gcnew Dictionary<String ^, array<String ^> ^>();
        fields["accounts"] = gcnew array<String^>{"person_id","username","role","active","password"};
        fields["classifications"] = gcnew array<String^>{"label","minimum_gpa"};
        fields["persons"] =
            gcnew array<String ^>{"full_name", "email", "phone", "date_of_birth", "address"};
        fields["students"] =
            gcnew array<String ^>{"person_id", "student_number", "programme_id", "admission_year"};
        fields["faculty"] =
            gcnew array<String ^>{"person_id", "staff_number", "department_id", "qualification"};
        fields["admins"] = gcnew array<String ^>{"person_id", "staff_number", "job_title"};
        fields["departments"] = gcnew array<String ^>{"name"};
        fields["programmes"] =
            gcnew array<String ^>{"department_id", "name", "required_credits", "minimum_gpa"};
        fields["courses"] = gcnew array<String ^>{"code", "title", "credits", "department_id"};
        fields["semesters"] = gcnew array<String ^>{"name", "registration_open"};
        fields["programme_courses"] =
            gcnew array<String ^>{"programme_id", "course_id", "required"};
        fields["offerings"] =
            gcnew array<String ^>{"course_id", "semester_id", "faculty_id", "capacity"};
        fields["fees"] =
            gcnew array<String ^>{"student_id", "semester_id", "kind", "amount", "description"};
    }
    property Session ^ Current {
        Session ^ get() {
            Require("");
            return session;
        }
    }
    static String ^ HashPassword(String ^ password, String ^ salt) {
        Rfc2898DeriveBytes ^ derive = gcnew Rfc2898DeriveBytes(
            password, Convert::FromBase64String(salt), 600000, HashAlgorithmName::SHA256);
        try {
            return Convert::ToBase64String(derive->GetBytes(32));
        } finally {
            delete derive;
        }
    }
    bool Login(String ^ username, String ^ password) {
        session = nullptr;
        DataTable ^ accounts = db->Query("SELECT a.*,p.full_name,p.email,p.phone,p.date_of_birth,p.address FROM accounts a JOIN "
                                         "persons p ON p.id=a.person_id WHERE a.username=@p0 AND a.active=1",
                                         gcnew array<Object ^>{username});
        if (accounts->Rows->Count != 1)
            return false;
        DataRow ^ a = accounts->Rows[0];
        array<Byte> ^ expected = Convert::FromBase64String(Convert::ToString(a["password_hash"]));
        array<Byte> ^ actual =
            Convert::FromBase64String(HashPassword(password, Convert::ToString(a["salt"])));
        int diff = expected->Length ^ actual->Length;
        for (int i = 0; i < Math::Min(expected->Length, actual->Length); i++)
            diff |= expected[i] ^ actual[i];
        if (diff != 0)
            return false;
        int person = Convert::ToInt32(a["person_id"]);
        String ^ role = Convert::ToString(a["role"]);
        if (role != "admin" && role != "student" && role != "faculty") return false;
        String ^ name = Convert::ToString(a["full_name"]);
        String ^ mail = Convert::ToString(a["email"]);
        Person ^ profile = nullptr;
        String ^ table = role == "student" ? "students" : role == "faculty" ? "faculty" : "admins";
        DataTable ^ sub = db->Query("SELECT * FROM " + table + " WHERE person_id=@p0",
                                    gcnew array<Object ^>{person});
        if (sub->Rows->Count != 1)
            return false;
        DataRow ^ r = sub->Rows[0];
        int id = Convert::ToInt32(r["id"]);
        if (role == "student")
            profile = gcnew Student(person, id, name, mail, Convert::ToInt32(r["programme_id"]),
                                    Convert::ToString(r["student_number"]));
        else if (role == "faculty")
            profile = gcnew Faculty(person, id, name, mail, Convert::ToInt32(r["department_id"]));
        else
            profile = gcnew Admin(person, id, name, mail, Convert::ToString(r["job_title"]));
        profile->Phone = Convert::ToString(a["phone"]);
        profile->DateOfBirth = Convert::ToDateTime(a["date_of_birth"]);
        profile->Address = Convert::ToString(a["address"]);
        if (role == "student") safe_cast<Student^>(profile)->AdmissionYear = Convert::ToInt32(r["admission_year"]);
        if (role == "faculty") {
            safe_cast<Faculty^>(profile)->StaffNumber = Convert::ToString(r["staff_number"]);
            safe_cast<Faculty^>(profile)->Qualification = Convert::ToString(r["qualification"]);
        }
        if (role == "admin") safe_cast<Admin^>(profile)->StaffNumber = Convert::ToString(r["staff_number"]);
        session = gcnew Session();
        session->AccountId = Convert::ToInt32(a["id"]);
        session->Profile = profile;
        return true;
    }
    void Logout() {
        session = nullptr;
    }
    array<String ^> ^
        Tables() {
            Require("admin");
            array<String ^> ^ names = gcnew array<String ^>(fields->Count);
            fields->Keys->CopyTo(names, 0);
            return names;
        } array<String ^> ^
        Fields(String ^ table) {
            Require("admin");
            if (!fields->ContainsKey(table))
                throw gcnew ArgumentException("Unknown table.");
            return fields[table];
        }
    DataTable^ Records(String^ table, int page, String^ search) {
        array<String^>^ cols = Fields(table);
        if (page < 0 || page > 100000) throw gcnew ArgumentException("Invalid page.");
        String^ select = table == "accounts" ? "id,person_id,username,role,active,'' AS password" : "*";
        String^ filter = "";
        array<Object^>^ args = gcnew array<Object^>(0);
        if (!String::IsNullOrWhiteSpace(search)) {
            // Never include passwords or hashes in search/display.
            String^ column = table == "accounts" ? "username" : cols[0];
            filter = " WHERE CAST(" + column + " AS CHAR) LIKE @p0";
            args = gcnew array<Object^>{"%" + search->Trim() + "%"};
        }
        return db->Query("SELECT " + select + " FROM " + table + filter + " ORDER BY id LIMIT 25 OFFSET " +
                         Convert::ToString(page * 25), args);
    }
    DataTable^ Records(String^ table, int page) { return Records(table, page, ""); }

private:
    void ValidateValues(String^ table, array<String^>^ cols, array<Object^>^ values) {
        if (values == nullptr || cols->Length != values->Length)
            throw gcnew ArgumentException("Incorrect field count.");
        for (int i = 0; i < cols->Length; ++i) {
            String^ name = cols[i];
            String^ value = Convert::ToString(values[i])->Trim();
            if (String::IsNullOrWhiteSpace(value)) throw gcnew ArgumentException("Complete " + name + ".");
            values[i] = value;
            if (name->EndsWith("_id") || name == "admission_year" || name == "credits" ||
                name == "required_credits" || name == "capacity" || name == "registration_open" || name == "required") {
                int number;
                if (!Int32::TryParse(value, number)) throw gcnew ArgumentException(name + " must be a whole number.");
                int low = (name == "registration_open" || name == "required") ? 0 : 1;
                int high = (name == "registration_open" || name == "required") ? 1 : Int32::MaxValue;
                if (name == "credits") high = 12;
                if (name == "required_credits") high = 300;
                if (name == "capacity") high = 10000;
                if (name == "admission_year") { low = 1950; high = 2200; }
                if (number < low || number > high) throw gcnew ArgumentException(name + " is outside its allowed range.");
                values[i] = number;
            }
            if (name == "minimum_gpa" || name == "amount") {
                Decimal number;
                if (!Decimal::TryParse(value, NumberStyles::AllowDecimalPoint | NumberStyles::AllowLeadingSign,
                                       CultureInfo::InvariantCulture, number))
                    throw gcnew ArgumentException(name + " must be a number; use a decimal point.");
                double n = Convert::ToDouble(number);
                if ((name == "minimum_gpa" && (n < 0 || n > 4)) || (name == "amount" && n <= 0))
                    throw gcnew ArgumentException(name + " is outside its allowed range.");
                values[i] = number;
            }
            if (name == "date_of_birth") {
                DateTime date;
                if (!DateTime::TryParseExact(value, "yyyy-MM-dd", CultureInfo::InvariantCulture,
                                             DateTimeStyles::None, date) || date > DateTime::Today)
                    throw gcnew ArgumentException("Use a valid birth date: yyyy-MM-dd.");
                values[i] = date;
            }
            if (name == "email" && !Regex::IsMatch(value, "^[^\\s@]+@[^\\s@]+[.][^\\s@]+$"))
                throw gcnew ArgumentException("Enter an email such as name@example.com.");
            if (name == "kind" && value != "charge" && value != "payment")
                throw gcnew ArgumentException("Fee kind must be charge or payment.");
        }
    }
    void SaveRecordCore(String^ table, int id, array<Object^>^ values) {
        array<String ^> ^ cols = Fields(table);
        if (id < 0) throw gcnew ArgumentException("Invalid record ID.");
        ValidateValues(table, cols, values);
        if (id > 0 && db->Query("SELECT id FROM " + table + " WHERE id=@p0 FOR UPDATE",
                                gcnew array<Object^>{id})->Rows->Count != 1)
            throw gcnew ArgumentException("Record no longer exists.");
        // Preserve identity/history. Production edits need more specific workflows.
        if (id > 0 && (table == "students" || table == "faculty" || table == "admins")) {
            DataTable ^ old = db->Query("SELECT person_id FROM " + table + " WHERE id=@p0",
                                        gcnew array<Object ^>{id});
            if (old->Rows->Count != 1 ||
                Convert::ToInt32(old->Rows[0][0]) != Convert::ToInt32(values[0]))
                throw gcnew ArgumentException("Existing person_id cannot change.");
        }
        if (id > 0 && table == "courses") {
            DataTable ^ current =
                db->Query("SELECT credits FROM courses WHERE id=@p0", gcnew array<Object ^>{id});
            DataTable ^ used = db->Query("SELECT id FROM offerings WHERE course_id=@p0 LIMIT 1",
                                         gcnew array<Object ^>{id});
            if (current->Rows->Count != 1)
                throw gcnew ArgumentException("Course not found.");
            if (used->Rows->Count > 0 &&
                Convert::ToInt32(current->Rows[0][0]) != Convert::ToInt32(values[2]))
                throw gcnew InvalidOperationException(
                    "Credits cannot change after a course has been offered.");
        }
        if (id > 0 && table == "offerings") {
            DataTable ^ current =
                db->Query("SELECT course_id,semester_id FROM offerings WHERE id=@p0",
                          gcnew array<Object ^>{id});
            DataTable ^ used = db->Query("SELECT COUNT(*) FROM enrollments WHERE offering_id=@p0",
                                         gcnew array<Object ^>{id});
            if (current->Rows->Count != 1)
                throw gcnew ArgumentException("Offering not found.");
            int count = Convert::ToInt32(used->Rows[0][0]);
            if (count > 0 &&
                (Convert::ToInt32(current->Rows[0][0]) != Convert::ToInt32(values[0]) ||
                 Convert::ToInt32(current->Rows[0][1]) != Convert::ToInt32(values[1])))
                throw gcnew InvalidOperationException(
                    "An enrolled offering must keep its course and semester.");
            if (Convert::ToInt32(values[3]) < count)
                throw gcnew InvalidOperationException("Capacity is below current enrollment.");
        }
        if (id > 0 && table == "students") {
            DataTable ^ current = db->Query("SELECT programme_id FROM students WHERE id=@p0",
                                            gcnew array<Object ^>{id});
            DataTable ^ used = db->Query("SELECT id FROM enrollments WHERE student_id=@p0 LIMIT 1",
                                         gcnew array<Object ^>{id});
            if (current->Rows->Count == 1 && used->Rows->Count > 0 &&
                Convert::ToInt32(current->Rows[0][0]) != Convert::ToInt32(values[2]))
                throw gcnew InvalidOperationException(
                    "Programme transfer with enrollment history needs a separate workflow.");
        }
        StringBuilder ^ assignments = gcnew StringBuilder();
        array<String ^> ^ marks = gcnew array<String ^>(cols->Length);
        for (int i = 0; i < cols->Length; i++) {
            marks[i] = "@p" + Convert::ToString(i);
            if (i > 0)
                assignments->Append(",");
            assignments->Append(cols[i] + "=" + marks[i]);
        }
        if (id == 0)
            db->Execute("INSERT INTO " + table + " (" + String::Join(",", cols) + ") VALUES (" +
                            String::Join(",", marks) + ")",
                        values);
        else {
            array<Object ^> ^ all = gcnew array<Object ^>(values->Length + 1);
            Array::Copy(values, all, values->Length);
            all[values->Length] = id;
            db->Execute("UPDATE " + table + " SET " + assignments->ToString() + " WHERE id=@p" +
                            Convert::ToString(values->Length),
                        all);
        }
    }
public:
    void SaveRecord(String^ table, int id, array<Object^>^ values) {
        Fields(table);
        if (table == "accounts") { SaveAccount(id, values); return; }
        db->Begin();
        try { SaveRecordCore(table, id, values); db->Commit(); }
        catch (Exception^) { db->Rollback(); throw; }
    }
    void DeleteRecord(String^ table, int id) {
        Fields(table);
        if (table == "accounts") { DeleteAccount(id); return; }
        db->Begin();
        try { DeleteRecordCore(table,id); db->Commit(); }
        catch (Exception^) { db->Rollback(); throw; }
    }
private:
    void DeleteRecordCore(String^ table, int id) {
        if (db->Query("SELECT id FROM " + table + " WHERE id=@p0 FOR UPDATE", gcnew array<Object^>{id})->Rows->Count != 1)
            throw gcnew ArgumentException("Record not found.");
        if (table == "students" || table == "faculty" || table == "admins") {
            DataTable ^ a = db->Query("SELECT a.id FROM accounts a JOIN " + table +
                                          " r ON r.person_id=a.person_id WHERE r.id=@p0",
                                      gcnew array<Object ^>{id});
            if (a->Rows->Count > 0)
                throw gcnew InvalidOperationException(
                    "Profile has a login account; keep its history.");
        }
        if (db->Execute("DELETE FROM " + table + " WHERE id=@p0", gcnew array<Object ^>{id}) == 0)
            throw gcnew ArgumentException("Record not found.");
    }
public:
    void SaveAccount(int id, array<Object^>^ values) {
        Require("admin");
        if (values == nullptr || values->Length != 5) throw gcnew ArgumentException("Incorrect account fields.");
        int person;
        if (!Int32::TryParse(Convert::ToString(values[0]), person) || person <= 0)
            throw gcnew ArgumentException("Select a person.");
        String^ username = Convert::ToString(values[1])->Trim();
        String^ role = Convert::ToString(values[2]);
        String^ active = Convert::ToString(values[3]);
        String^ password = Convert::ToString(values[4]);
        if (username->Length < 3 || username->Length > 60) throw gcnew ArgumentException("Username must have 3 to 60 characters.");
        if (role != "admin" && role != "student" && role != "faculty") throw gcnew ArgumentException("Choose admin, student or faculty.");
        if (active != "0" && active != "1") throw gcnew ArgumentException("Active must be 0 or 1.");
        if ((id == 0 || password->Length > 0) && password->Length < 8)
            throw gcnew ArgumentException("New passwords need at least 8 characters. Leave blank when editing to keep the password.");
        String^ profile = role == "student" ? "students" : role == "faculty" ? "faculty" : "admins";
        db->Begin();
        try {
            if (db->Query("SELECT id FROM " + profile + " WHERE person_id=@p0 FOR UPDATE", gcnew array<Object^>{person})->Rows->Count != 1)
                throw gcnew ArgumentException("Create that person's matching role profile first.");
            DataTable^ admins = db->Query("SELECT id FROM accounts WHERE role='admin' AND active=1 ORDER BY id FOR UPDATE", gcnew array<Object^>(0));
            if (id > 0) {
                DataTable^ old = db->Query("SELECT * FROM accounts WHERE id=@p0 FOR UPDATE", gcnew array<Object^>{id});
                if (old->Rows->Count != 1) throw gcnew ArgumentException("Account not found.");
                DataRow^ row = old->Rows[0];
                if (Convert::ToInt32(row["person_id"]) != person) throw gcnew ArgumentException("An account cannot change its person.");
                if (id == session->AccountId && (role != "admin" || active != "1"))
                    throw gcnew ArgumentException("You cannot deactivate or change your own admin role.");
                if (Convert::ToString(row["role"]) == "admin" && Convert::ToInt32(row["active"]) == 1 &&
                    (role != "admin" || active != "1") && admins->Rows->Count <= 1)
                    throw gcnew ArgumentException("Keep at least one active admin.");
            }
            String^ salt = "";
            String^ hash = "";
            if (id == 0 || password->Length > 0) {
                array<Byte>^ bytes = gcnew array<Byte>(16);
                RandomNumberGenerator^ rng = RandomNumberGenerator::Create();
                try { rng->GetBytes(bytes); } finally { delete rng; }
                salt = Convert::ToBase64String(bytes);
                hash = HashPassword(password, salt);
            }
            if (id == 0)
                db->Execute("INSERT INTO accounts(person_id,username,role,active,salt,password_hash) VALUES(@p0,@p1,@p2,@p3,@p4,@p5)",
                            gcnew array<Object^>{person, username, role, Int32::Parse(active), salt, hash});
            else {
                db->Execute("UPDATE accounts SET username=@p0,role=@p1,active=@p2 WHERE id=@p3",
                            gcnew array<Object^>{username, role, Int32::Parse(active), id});
                if (password->Length > 0)
                    db->Execute("UPDATE accounts SET salt=@p0,password_hash=@p1 WHERE id=@p2", gcnew array<Object^>{salt,hash,id});
            }
            db->Commit();
        } catch (Exception^) { db->Rollback(); throw; }
    }
    void DeleteAccount(int id) {
        Require("admin");
        if (id == session->AccountId) throw gcnew ArgumentException("You cannot delete your own signed-in account.");
        db->Begin();
        try {
            DataTable^ admins = db->Query("SELECT id FROM accounts WHERE role='admin' AND active=1 ORDER BY id FOR UPDATE", gcnew array<Object^>(0));
            DataTable^ old = db->Query("SELECT role,active FROM accounts WHERE id=@p0 FOR UPDATE", gcnew array<Object^>{id});
            if (old->Rows->Count != 1) throw gcnew ArgumentException("Account not found.");
            if (Convert::ToString(old->Rows[0]["role"]) == "admin" && Convert::ToInt32(old->Rows[0]["active"]) == 1 && admins->Rows->Count <= 1)
                throw gcnew ArgumentException("Keep at least one active admin.");
            db->Execute("DELETE FROM accounts WHERE id=@p0", gcnew array<Object^>{id});
            db->Commit();
        } catch (Exception^) { db->Rollback(); throw; }
    }
    // Admin foreign-key selectors keep database IDs out of manually typed input.
    DataTable ^ Lookup(String ^ field) {
        Require("admin");
        if (field == "role" || field == "kind" || field == "active" || field == "registration_open" || field == "required") {
            DataTable^ choices = gcnew DataTable();
            choices->Columns->Add("id", String::typeid); choices->Columns->Add("label", String::typeid);
            array<String^>^ items;
            if (field == "role") items = gcnew array<String^>{"admin","student","faculty"};
            else if (field == "kind") items = gcnew array<String^>{"charge","payment"};
            else items = gcnew array<String^>{"0","1"};
            for each (String^ item in items) choices->Rows->Add(gcnew array<Object^>{item,item});
            return choices;
        }
        if (field == "person_id")
            return db->Query("SELECT id,full_name AS label FROM persons ORDER BY full_name",
                             gcnew array<Object ^>(0));
        if (field == "department_id")
            return db->Query("SELECT id,name AS label FROM departments ORDER BY name",
                             gcnew array<Object ^>(0));
        if (field == "programme_id")
            return db->Query("SELECT id,name AS label FROM programmes ORDER BY name",
                             gcnew array<Object ^>(0));
        if (field == "course_id")
            return db->Query(
                "SELECT id,CONCAT(code,' - ',title) AS label FROM courses ORDER BY code",
                gcnew array<Object ^>(0));
        if (field == "semester_id")
            return db->Query("SELECT id,name AS label FROM semesters ORDER BY id",
                             gcnew array<Object ^>(0));
        if (field == "student_id")
            return db->Query("SELECT s.id,CONCAT(s.student_number,' - ',p.full_name) AS label FROM "
                             "students s JOIN persons p ON p.id=s.person_id",
                             gcnew array<Object ^>(0));
        if (field == "faculty_id")
            return db->Query("SELECT f.id,CONCAT(f.staff_number,' - ',p.full_name) AS label FROM "
                             "faculty f JOIN persons p ON p.id=f.person_id",
                             gcnew array<Object ^>(0));
        return nullptr;
    }
    DataTable^ GradeScale() {
        Require("");
        return db->Query("SELECT letter FROM grade_scale ORDER BY points DESC", gcnew array<Object^>(0));
    }
    DataTable^ Offerings() {
        Require("");
        String^ sql = "SELECT o.id,CONCAT(c.code,' - ',s.name,' - faculty ',o.faculty_id) AS label,o.faculty_id,o.capacity "
                      "FROM offerings o JOIN courses c ON c.id=o.course_id JOIN semesters s ON s.id=o.semester_id";
        if (session->Profile->Role() == "faculty")
            return db->Query(sql + " WHERE o.faculty_id=@p0 ORDER BY o.id", gcnew array<Object^>{safe_cast<Faculty^>(session->Profile)->FacultyId});
        return db->Query(sql + " ORDER BY o.id", gcnew array<Object^>(0));
    }
    DataTable ^ Registrations(int student) {
        int id = StudentId(student);
        return db->Query(
            "SELECT e.id,c.code,c.title,s.name AS semester,COALESCE(g.letter,'Pending') AS grade "
            "FROM enrollments e JOIN offerings o ON o.id=e.offering_id JOIN courses c ON "
            "c.id=o.course_id JOIN semesters s ON s.id=o.semester_id LEFT JOIN grades g ON "
            "g.enrollment_id=e.id WHERE e.student_id=@p0 ORDER BY e.id",
            gcnew array<Object ^>{id});
    }
    void Register(int student, int offering) { SaveEnrollment(student, offering, 0); }
    void ChangeOffering(int enrollment, int offering) {
        Require("");
        DataTable^ row = db->Query("SELECT student_id FROM enrollments WHERE id=@p0", gcnew array<Object^>{enrollment});
        if (row->Rows->Count != 1) throw gcnew ArgumentException("Enrollment not found.");
        SaveEnrollment(Convert::ToInt32(row->Rows[0][0]), offering, enrollment);
    }
private:
    void SaveEnrollment(int student, int offering, int enrollment) {
        int sid = StudentId(student);
        db->Begin();
        try {
            DataTable^ st = db->Query("SELECT programme_id FROM students WHERE id=@p0 FOR UPDATE", gcnew array<Object^>{sid});
            if (st->Rows->Count != 1) throw gcnew ArgumentException("Student not found.");
            if (enrollment != 0) {
                DataTable^ old = db->Query("SELECT e.student_id,s.registration_open FROM enrollments e JOIN offerings o ON o.id=e.offering_id JOIN semesters s ON s.id=o.semester_id WHERE e.id=@p0 FOR UPDATE", gcnew array<Object^>{enrollment});
                if (old->Rows->Count != 1 || Convert::ToInt32(old->Rows[0]["student_id"]) != sid)
                    throw gcnew ArgumentException("Enrollment not found.");
                if (Convert::ToInt32(old->Rows[0]["registration_open"]) != 1)
                    throw gcnew InvalidOperationException("The original registration period is closed.");
                if (db->Query("SELECT id FROM grades WHERE enrollment_id=@p0", gcnew array<Object^>{enrollment})->Rows->Count > 0)
                    throw gcnew InvalidOperationException("A graded enrollment cannot change its offering.");
            }
            DataTable^ o = db->Query("SELECT o.course_id,o.capacity,s.registration_open FROM offerings o JOIN semesters s ON s.id=o.semester_id WHERE o.id=@p0 FOR UPDATE", gcnew array<Object^>{offering});
            if (o->Rows->Count != 1) throw gcnew ArgumentException("Offering not found.");
            if (Convert::ToInt32(o->Rows[0]["registration_open"]) != 1)
                throw gcnew InvalidOperationException("Registration is closed.");
            if (db->Query("SELECT id FROM programme_courses WHERE programme_id=@p0 AND course_id=@p1", gcnew array<Object^>{st->Rows[0][0],o->Rows[0]["course_id"]})->Rows->Count == 0)
                throw gcnew InvalidOperationException("Course is outside the student's programme.");
            if (db->Query("SELECT id FROM enrollments WHERE student_id=@p0 AND offering_id=@p1 AND id<>@p2", gcnew array<Object^>{sid,offering,enrollment})->Rows->Count > 0)
                throw gcnew InvalidOperationException("Student is already registered for that offering.");
            int count = Convert::ToInt32(db->Query("SELECT COUNT(*) FROM enrollments WHERE offering_id=@p0 AND id<>@p1", gcnew array<Object^>{offering,enrollment})->Rows[0][0]);
            if (count >= Convert::ToInt32(o->Rows[0]["capacity"]))
                throw gcnew InvalidOperationException("Offering is full.");
            if (enrollment == 0)
                db->Execute("INSERT INTO enrollments(student_id,offering_id) VALUES(@p0,@p1)", gcnew array<Object^>{sid,offering});
            else
                db->Execute("UPDATE enrollments SET offering_id=@p0 WHERE id=@p1", gcnew array<Object^>{offering,enrollment});
            db->Commit();
        } catch (Exception^) { db->Rollback(); throw; }
    }
public:
    void Withdraw(int enrollment) {
        Require("");
        db->Begin();
        try {
            DataTable ^ e = db->Query("SELECT e.student_id,s.registration_open FROM enrollments e "
                                      "JOIN offerings o ON o.id=e.offering_id JOIN semesters s ON "
                                      "s.id=o.semester_id WHERE e.id=@p0 FOR UPDATE",
                                      gcnew array<Object ^>{enrollment});
            if (e->Rows->Count != 1)
                throw gcnew ArgumentException("Enrollment not found.");
            StudentId(Convert::ToInt32(e->Rows[0][0]));
            if (Convert::ToInt32(e->Rows[0][1]) != 1)
                throw gcnew InvalidOperationException("Registration is closed.");
            db->Execute("DELETE FROM enrollments WHERE id=@p0", gcnew array<Object ^>{enrollment});
            db->Commit();
        } catch (Exception ^) {
            db->Rollback();
            throw;
        } // A grade FK prevents deleting a graded enrollment.
    }
    DataTable ^ ClassList(int offering) {
        Require("");
        if (session->Profile->Role() == "student")
            throw gcnew UnauthorizedAccessException("Faculty/admin only.");
        if (session->Profile->Role() == "faculty") {
            DataTable ^ a = db->Query(
                "SELECT id FROM offerings WHERE id=@p0 AND faculty_id=@p1",
                gcnew array<Object ^>{offering, safe_cast<Faculty ^>(session->Profile)->FacultyId});
            if (a->Rows->Count == 0)
                throw gcnew UnauthorizedAccessException("This offering is not assigned to you.");
        }
        return db->Query(
            "SELECT e.id,p.full_name,s.student_number,COALESCE(g.letter,'Pending') AS grade FROM "
            "enrollments e JOIN students s ON s.id=e.student_id JOIN persons p ON p.id=s.person_id "
            "LEFT JOIN grades g ON g.enrollment_id=e.id WHERE e.offering_id=@p0 ORDER BY e.id",
            gcnew array<Object ^>{offering});
    }
    void SaveGrade(int enrollment, String^ letter) {
        Require("");
        db->Begin();
        try {
            GradeAccess(enrollment);
            db->Execute("INSERT INTO grades(enrollment_id,letter) VALUES(@p0,@p1) ON DUPLICATE KEY UPDATE letter=@p1", gcnew array<Object^>{enrollment,letter});
            db->Commit();
        } catch (Exception^) { db->Rollback(); throw; }
    }
    void DeleteGrade(int enrollment) {
        Require("");
        db->Begin();
        try {
            GradeAccess(enrollment);
            if (db->Execute("DELETE FROM grades WHERE enrollment_id=@p0", gcnew array<Object^>{enrollment}) == 0)
                throw gcnew ArgumentException("No grade is stored for this enrollment.");
            db->Commit();
        } catch (Exception^) { db->Rollback(); throw; }
    }
    DataTable ^ Fees(int student) {
        int id = StudentId(student);
        return db->Query(
            "SELECT f.id,s.name AS semester,f.kind,f.amount,f.description FROM fees f JOIN "
            "semesters s ON s.id=f.semester_id WHERE f.student_id=@p0 ORDER BY f.id",
            gcnew array<Object ^>{id});
    }
    String ^ TranscriptText(int student) {
        int sid = StudentId(student);
        DataTable ^ who = db->Query("SELECT p.full_name,s.student_number FROM students s JOIN "
                                    "persons p ON p.id=s.person_id WHERE s.id=@p0",
                                    gcnew array<Object ^>{sid});
        if (who->Rows->Count != 1)
            throw gcnew ArgumentException("Student not found.");
        DataTable ^ rows = db->Query(
            "SELECT c.id,c.code,c.title,c.credits,s.name AS semester,COALESCE(g.letter,'Pending') "
            "AS letter,COALESCE(gs.points,0) AS points,COALESCE(gs.passing,0) AS passing FROM "
            "enrollments e JOIN offerings o ON o.id=e.offering_id JOIN courses c ON "
            "c.id=o.course_id JOIN semesters s ON s.id=o.semester_id LEFT JOIN grades g ON "
            "g.enrollment_id=e.id LEFT JOIN grade_scale gs ON gs.letter=g.letter WHERE "
            "e.student_id=@p0 ORDER BY o.semester_id,c.code",
            gcnew array<Object ^>{sid});
        Transcript ^ transcript = gcnew Transcript();
        Dictionary<String^, Transcript^>^ semesterResults = gcnew Dictionary<String^, Transcript^>();
        StringBuilder ^ text = gcnew StringBuilder("UARMS - SAMPLE TRANSCRIPT\r\n");
        text->AppendLine(Convert::ToString(who->Rows[0]["full_name"]) + " | " +
                         Convert::ToString(who->Rows[0]["student_number"]));
        for each (DataRow ^ row in rows->Rows) {
            text->AppendLine(Convert::ToString(row["semester"]) + " | " +
                             Convert::ToString(row["code"]) + " | " +
                             Convert::ToString(row["title"]) + " | " +
                             Convert::ToString(row["credits"]) + " credits | " +
                             Convert::ToString(row["letter"]));
            if (Convert::ToString(row["letter"]) != "Pending") {
                Course ^ course = gcnew Course();
                course->Id = Convert::ToInt32(row["id"]);
                course->Code = Convert::ToString(row["code"]);
                course->Title = Convert::ToString(row["title"]);
                course->Credits = Convert::ToInt32(row["credits"]);
                Grade ^ grade = gcnew Grade();
                grade->Subject = course;
                grade->Letter = Convert::ToString(row["letter"]);
                grade->Points = Convert::ToDouble(row["points"]);
                grade->Passing = Convert::ToInt32(row["passing"]) == 1;
                transcript->Add(grade);
                String^ semester = Convert::ToString(row["semester"]);
                if (!semesterResults->ContainsKey(semester)) semesterResults[semester] = gcnew Transcript();
                semesterResults[semester]->Add(grade);
            }
        }
        DataTable ^ balance = db->Query("SELECT COALESCE(SUM(CASE WHEN kind='charge' THEN amount "
                                        "ELSE -amount END),0) FROM fees WHERE student_id=@p0",
                                        gcnew array<Object ^>{sid});
        text->AppendLine(String::Format(CultureInfo::InvariantCulture, "\r\nGPA: {0:F2}", transcript->Gpa()));
        for each (String^ semester in semesterResults->Keys)
            text->AppendLine(String::Format(CultureInfo::InvariantCulture,"{0} GPA: {1:F2}",semester,semesterResults[semester]->Gpa()));
        text->AppendLine("Passed credits: " + Convert::ToString(transcript->PassedCredits()));
        text->AppendLine("Fee balance (GHS): " + Convert::ToString(balance->Rows[0][0]));
        text->AppendLine(
            "DEMO RULES: all graded attempts count; passed credits counted once per course.");
        return text->ToString();
    }
    DataTable ^ Graduating(int programme) {
        Require("admin");
        return db->Query(
            "SELECT s.student_number,p.full_name,ROUND(a.gpa,2) AS gpa,cr.credits,"
            "COALESCE((SELECT cl.label FROM classifications cl WHERE cl.minimum_gpa<=a.gpa ORDER "
            "BY cl.minimum_gpa DESC LIMIT 1),'Unclassified') AS graduating_class "
            "FROM students s JOIN persons p ON p.id=s.person_id JOIN programmes pr ON "
            "pr.id=s.programme_id "
            "JOIN (SELECT e.student_id,SUM(c.credits*gs.points)/SUM(c.credits) AS gpa FROM "
            "enrollments e JOIN offerings o ON o.id=e.offering_id JOIN courses c ON "
            "c.id=o.course_id JOIN grades g ON g.enrollment_id=e.id JOIN grade_scale gs ON "
            "gs.letter=g.letter GROUP BY e.student_id) a ON a.student_id=s.id "
            "JOIN (SELECT passed.student_id,SUM(passed.credits) AS credits FROM (SELECT DISTINCT "
            "e.student_id,c.id,c.credits FROM enrollments e JOIN offerings o ON o.id=e.offering_id "
            "JOIN courses c ON c.id=o.course_id JOIN grades g ON g.enrollment_id=e.id JOIN "
            "grade_scale gs ON gs.letter=g.letter WHERE gs.passing=1) passed GROUP BY "
            "passed.student_id) cr ON cr.student_id=s.id "
            "WHERE s.programme_id=@p0 AND a.gpa>=pr.minimum_gpa AND "
            "cr.credits>=pr.required_credits "
            "AND NOT EXISTS(SELECT 1 FROM enrollments e LEFT JOIN grades g ON g.enrollment_id=e.id "
            "WHERE e.student_id=s.id AND g.id IS NULL) "
            "AND NOT EXISTS(SELECT 1 FROM programme_courses pc WHERE "
            "pc.programme_id=s.programme_id AND pc.required=1 AND NOT EXISTS(SELECT 1 FROM "
            "enrollments e JOIN offerings o ON o.id=e.offering_id JOIN grades g ON "
            "g.enrollment_id=e.id JOIN grade_scale gs ON gs.letter=g.letter WHERE "
            "e.student_id=s.id AND o.course_id=pc.course_id AND gs.passing=1)) ORDER BY a.gpa DESC",
            gcnew array<Object ^>{programme});
    }
};
} // namespace UARMS
