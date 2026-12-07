#pragma once
// Run on Windows against the untouched demonstration database: Start-UARMS.ps1 -Check.
// These exercise the actual compiled AcademicService, not a second implementation.
#include "AcademicService.h"
namespace UARMS {
public ref class ServiceChecks {
private:
    StringBuilder^ log;
    int failures;
    void Check(bool result, String^ description) {
        log->AppendLine((result ? "PASS " : "FAIL ") + description);
        if (!result) ++failures;
    }
    int RunAll(AcademicService^ service) {
        log = gcnew StringBuilder("UARMS WINDOWS SERVICE CHECKS\r\n"); failures = 0;
        int temporaryEnrollment = 0;
        try {
            Check(!service->Login("admin", "wrong"), "Incorrect password rejected");
            Check(service->Login("admin", "AdminDemo!26"), "Admin login");
            Check(service->Current->Profile->Role() == "admin", "Person polymorphism identifies admin");
            Check(service->Records("students",0)->Rows->Count == 4, "All four demo students displayed");
            Check(!service->Records("accounts",0)->Columns->Contains("password_hash"), "Account grid excludes password hashes");
            Check(service->Records("persons",0,"%' OR 1=1 --")->Rows->Count == 0, "Search input remains a parameter");
            Check(service->TranscriptText(1)->Contains("3.50"), "Ama's weighted GPA is 3.50");
            DataTable^ graduating = service->Graduating(1);
            Check(graduating->Rows->Count == 1 && Convert::ToString(graduating->Rows[0]["student_number"]) == "DEMO001", "Only Ama qualifies initially");
            try {
                service->SaveAccount(service->Current->AccountId,gcnew array<Object^>{3,"admin","admin",0,""});
                Check(false,"Self-deactivation rejected");
            } catch (ArgumentException^) { Check(true,"Self-deactivation rejected"); }
            // End-to-end enrollment CRUD using Dan, who initially has no enrollments.
            service->Register(4,3);
            DataTable^ registrations = service->Registrations(4);
            temporaryEnrollment = Convert::ToInt32(registrations->Rows[0]["id"]);
            Check(registrations->Rows->Count == 1, "Registration persists to MySQL");
            service->ChangeOffering(temporaryEnrollment,4);
            Check(Convert::ToString(service->Registrations(4)->Rows[0]["code"]) == "CS102", "Enrollment offering can be updated");
            try { service->Register(4,4); Check(false,"Duplicate enrollment rejected"); }
            catch (InvalidOperationException^) { Check(true,"Duplicate enrollment rejected"); }
            try { service->Register(2,4); Check(false,"Full offering rejected"); }
            catch (InvalidOperationException^) { Check(true,"Full offering rejected"); }
            service->Withdraw(temporaryEnrollment); temporaryEnrollment = 0;
            Check(service->Registrations(4)->Rows->Count == 0, "Withdrawal deletes an ungraded enrollment");
            Check(service->Login("student","StudentDemo!26"),"Student login");
            Check(service->TranscriptText(0)->Contains("DEMO001"),"Student can view own transcript");
            try { service->TranscriptText(2); Check(false,"Other student's transcript blocked"); }
            catch (UnauthorizedAccessException^) { Check(true,"Other student's transcript blocked"); }
            try { service->Records("persons",0); Check(false,"Student cannot use admin CRUD"); }
            catch (UnauthorizedAccessException^) { Check(true,"Student cannot use admin CRUD"); }
            try { service->Register(0,5); Check(false,"Outside-programme registration blocked"); }
            catch (InvalidOperationException^) { Check(true,"Outside-programme registration blocked"); }
            try { service->Register(0,6); Check(false,"Closed-semester registration blocked"); }
            catch (InvalidOperationException^) { Check(true,"Closed-semester registration blocked"); }
            Check(service->Login("faculty","FacultyDemo!26"),"Faculty login");
            Check(service->ClassList(1)->Rows->Count == 3,"Assigned faculty can load their class");
            try { service->ClassList(4); Check(false,"Other faculty's class blocked"); }
            catch (UnauthorizedAccessException^) { Check(true,"Other faculty's class blocked"); }
            service->SaveGrade(1,"A"); // Preserve the fixture's original grade.
            Check(Convert::ToString(service->ClassList(1)->Rows[0]["grade"]) == "A", "Assigned faculty can save a grade");
            service->Logout();
            try { service->Offerings(); Check(false,"Logged-out service call blocked"); }
            catch (UnauthorizedAccessException^) { Check(true,"Logged-out service call blocked"); }
        } catch (Exception^ ex) { ++failures; log->AppendLine("ERROR " + ex->ToString()); }
        finally {
            if (temporaryEnrollment != 0) {
                try { service->Login("admin","AdminDemo!26"); service->Withdraw(temporaryEnrollment); }
                catch (Exception^ ex) { ++failures; log->AppendLine("CLEANUP ERROR " + ex->Message); }
            }
            service->Logout();
        }
        log->AppendLine("Failures: " + Convert::ToString(failures));
        IO::File::WriteAllText(IO::Path::Combine(Environment::CurrentDirectory,"Windows_Service_Checks.txt"),log->ToString());
        return failures == 0 ? 0 : 1;
    }
public:
    static int Run(AcademicService^ service) { return (gcnew ServiceChecks())->RunAll(service); }
};
}
