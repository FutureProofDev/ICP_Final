#using <System.dll>
#using <System.Core.dll>
#using <System.Data.dll>
#using <System.Xml.dll>
#using <System.Drawing.dll>
#using <System.Windows.Forms.dll>

#include "Forms.h"
#include "ServiceChecks.h"
#include "frmLogin.h"

using namespace UARMS;

[STAThreadAttribute]
int main(array<System::String^>^ args) {
    Application::EnableVisualStyles();
    Application::SetCompatibleTextRenderingDefault(false);

    Database^ db = nullptr;

    try {
        String^ sslMode =
            Enum::IsDefined(MySqlSslMode::typeid, "Disabled")
            ? "Disabled"
            : "None";

        // Uses the database account created by 03_application_user.sql.
        String^ setting =
            "Server=127.0.0.1;"
            "Port=3306;"
            "Database=uarms_complete;"
            "Uid=uarms_app;"
            "Pwd=DbSample!26;"
            "Connection Timeout=10;"
            "SslMode=" + sslMode + ";";

        db = gcnew Database(setting);

        AcademicService^ service = gcnew AcademicService(db);

        if (args->Length > 0 && args[0] == "--check")
            return ServiceChecks::Run(service);

        UARMS::frmLogin^ login = gcnew UARMS::frmLogin();
        login->SetService(service);
        Application::Run(login);
    }
    catch (Exception^ ex) {
        MessageBox::Show(ex->ToString(), "UARMS startup details");
        return 1;
    }
    finally {
        if (db != nullptr)
            delete db;
    }

    return 0;
}
