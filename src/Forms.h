#pragma once
// NATALIE: these forms are created in code so there are no missing Designer files.
#include "AcademicService.h"
using namespace System::Windows::Forms;
using namespace System::Drawing;
using namespace System::IO;
namespace UARMS {
public ref class EditorForm : public Form {
  private:
    array<Control ^> ^ editors;
    array<String^>^ fieldNames;
    void Accept(Object ^, EventArgs ^) {
        for (int i = 0; i < editors->Length; ++i)
            if (fieldNames[i] != "password" && String::IsNullOrWhiteSpace(editors[i]->Text)) {
                MessageBox::Show("Complete all fields.");
                return;
            }
        DialogResult = System::Windows::Forms::DialogResult::OK;
    }

  public:
    EditorForm(AcademicService ^ service, String ^ table, DataRowView ^ existing) {
        Text = existing == nullptr ? "Add record" : "Edit record";
        Width = 540;
        Height = 540;
        StartPosition = FormStartPosition::CenterParent;
        AutoScroll = true;
        array<String ^> ^ names = service->Fields(table);
        fieldNames = names;
        Font = gcnew Drawing::Font("Segoe UI", 10);
        editors = gcnew array<Control ^>(names->Length);
        TableLayoutPanel ^ layout = gcnew TableLayoutPanel();
        layout->Dock = DockStyle::Top;
        layout->AutoSize = true;
        layout->ColumnCount = 2;
        layout->Padding = System::Windows::Forms::Padding(15);
        Controls->Add(layout);
        for (int i = 0; i < names->Length; i++) {
            Label ^ label = gcnew Label();
            label->Text = names[i] == "password" ? "password (blank = keep when editing)" : names[i];
            label->AutoSize = true;
            label->Margin = System::Windows::Forms::Padding(5, 10, 10, 5);
            layout->Controls->Add(label, 0, i);
            DataTable ^ options = service->Lookup(names[i]);
            Control ^ editor;
            if (options != nullptr) {
                ComboBox ^ combo = gcnew ComboBox();
                combo->DropDownStyle = ComboBoxStyle::DropDownList;
                combo->DisplayMember = "label";
                combo->ValueMember = "id";
                combo->DataSource = options;
                if (existing != nullptr)
                    combo->SelectedValue = Convert::ChangeType(existing[names[i]], options->Columns["id"]->DataType, Globalization::CultureInfo::InvariantCulture);
                editor = combo;
            } else {
                TextBox ^ text = gcnew TextBox();
                if (names[i] == "password") text->UseSystemPasswordChar = true;
                if (existing != nullptr) {
                    Object ^ value = existing[names[i]];
                    if (value->GetType() == DateTime::typeid)
                        text->Text = Convert::ToDateTime(value).ToString("yyyy-MM-dd");
                    else
                        text->Text = Convert::ToString(value);
                }
                editor = text;
            }
            editor->Width = 300;
            editors[i] = editor;
            layout->Controls->Add(editor, 1, i);
        }
        Button ^ save = gcnew Button();
        save->Text = "Save";
        save->Click += gcnew EventHandler(this, &EditorForm::Accept);
        layout->Controls->Add(save, 1, names->Length);
        AcceptButton = save;
        Button^ cancel = gcnew Button();
        cancel->Text = "Cancel";
        cancel->AutoSize = true;
        cancel->DialogResult = System::Windows::Forms::DialogResult::Cancel;
        layout->Controls->Add(cancel, 1, names->Length + 1);
        CancelButton = cancel;
    }
    array<Object ^> ^ Values() {
        array<Object ^> ^ values = gcnew array<Object ^>(editors->Length);
        for (int i = 0; i < values->Length; i++) {
            ComboBox ^ combo = dynamic_cast<ComboBox ^>(editors[i]);
            values[i] = combo == nullptr ? static_cast<Object ^>(fieldNames[i] == "password" ? editors[i]->Text : editors[i]->Text->Trim())
                                         : combo->SelectedValue;
        }
        return values;
    }
};
public ref class ReportForm : public Form {
  private:
    RichTextBox ^ report;
    void Save(Object ^, EventArgs ^) {
        SaveFileDialog ^ dialog = gcnew SaveFileDialog();
        dialog->Filter = "Text report|*.txt";
        dialog->FileName = "transcript.txt";
        if (dialog->ShowDialog() == System::Windows::Forms::DialogResult::OK) {
            try {
                File::WriteAllText(dialog->FileName, report->Text);
            } catch (Exception ^ ex) {
                MessageBox::Show(ex->Message);
            }
        }
        delete dialog;
    }

  public:
    ReportForm(String ^ text) {
        Text = "Transcript";
        Width = 850;
        Height = 600;
        report = gcnew RichTextBox();
        report->Dock = DockStyle::Fill;
        report->ReadOnly = true;
        report->Font = gcnew Drawing::Font("Consolas", 11);
        report->Text = text;
        Controls->Add(report);
        Button ^ save = gcnew Button();
        save->Text = "Export text";
        save->Dock = DockStyle::Bottom;
        save->Height = 40;
        save->Click += gcnew EventHandler(this, &ReportForm::Save);
        Controls->Add(save);
    }
};
public ref class MainForm : public Form {
  private:
    AcademicService ^ service;
    ComboBox ^ tableBox;
    ComboBox ^ studentBox;
    ComboBox ^ offeringBox;
    ComboBox ^ gradeBox;
    ComboBox ^ programmeBox;
    DataGridView ^ records;
    DataGridView ^ enrollments;
    DataGridView ^ reports;
    int page;
    String ^ role;
    TextBox^ searchBox;
    Label^ pageLabel;
    Button ^ AddButton(FlowLayoutPanel ^ bar, String ^ title, EventHandler ^ click) {
        Button ^ button = gcnew Button();
        button->Text = title;
        button->AutoSize = true;
        button->Height = 32;
        button->Click += click;
        bar->Controls->Add(button);
        return button;
    }
    DataGridView ^ Grid(TabPage ^ tab, FlowLayoutPanel ^ bar) {
        DataGridView ^ grid = gcnew DataGridView();
        grid->Dock = DockStyle::Fill;
        grid->ReadOnly = true;
        grid->AllowUserToAddRows = false;
        grid->AllowUserToDeleteRows = false;
        grid->SelectionMode = DataGridViewSelectionMode::FullRowSelect;
        grid->MultiSelect = false;
        grid->AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode::Fill;
        tab->Controls->Add(grid);
        bar->Dock = DockStyle::Top;
        bar->Height = 115;
        bar->AutoScroll = true;
        bar->WrapContents = true;
        tab->Controls->Add(bar);
        return grid;
    }
    int Student() {
        return role == "admin" ? (studentBox->SelectedValue == nullptr
                                      ? 0
                                      : Convert::ToInt32(studentBox->SelectedValue))
                               : 0;
    }
    int Offering() {
        if (offeringBox->SelectedValue == nullptr)
            throw gcnew ArgumentException("Select a course offering.");
        return Convert::ToInt32(offeringBox->SelectedValue);
    }
    DataRowView ^ Selected(DataGridView ^ grid) {
        if (grid->CurrentRow == nullptr)
            throw gcnew ArgumentException("Select a row first.");
        return safe_cast<DataRowView ^>(grid->CurrentRow->DataBoundItem);
    }
    int SelectedEnrollment() {
        return Convert::ToInt32(Selected(enrollments)["id"]);
    }
    void ReloadPickers() {
        offeringBox->DisplayMember = "label";
        offeringBox->ValueMember = "id";
        offeringBox->DataSource = service->Offerings();
        if (role == "admin") {
            studentBox->DisplayMember = "label";
            studentBox->ValueMember = "id";
            studentBox->DataSource = service->Lookup("student_id");
            programmeBox->DisplayMember = "label";
            programmeBox->ValueMember = "id";
            programmeBox->DataSource = service->Lookup("programme_id");
        }
    }
    void RefreshRecords() {
        String^ table = Convert::ToString(tableBox->SelectedItem);
        records->DataSource = service->Records(table, page, searchBox->Text);
        if (table == "accounts") records->Columns["password"]->Visible = false;
        pageLabel->Text = "Page " + Convert::ToString(page + 1) + " | 25 rows/page | search matches first editable field (username for accounts)";
    }
    void TableChanged(Object ^, EventArgs ^) {
        try {
            page = 0;
            searchBox->Clear();
            RefreshRecords();
        } catch (Exception ^ ex) {
            MessageBox::Show(ex->Message);
        }
    }
    void NewRecord(Object ^, EventArgs ^) {
        try {
            String ^ table = Convert::ToString(tableBox->SelectedItem);
            EditorForm ^ form = gcnew EditorForm(service, table, nullptr);
            try {
                while (form->ShowDialog(this) == System::Windows::Forms::DialogResult::OK) {
                    try { service->SaveRecord(table, 0, form->Values()); break; }
                    catch (Exception^ ex) { MessageBox::Show(this, ex->Message, "Could not save"); }
                }
                RefreshRecords();
                ReloadPickers();
            } finally {
                delete form;
            }
        } catch (Exception ^ ex) {
            MessageBox::Show(ex->Message);
        }
    }
    void EditRecord(Object ^, EventArgs ^) {
        try {
            String ^ table = Convert::ToString(tableBox->SelectedItem);
            DataRowView ^ row = Selected(records);
            EditorForm ^ form = gcnew EditorForm(service, table, row);
            try {
                while (form->ShowDialog(this) == System::Windows::Forms::DialogResult::OK) {
                    try { service->SaveRecord(table, Convert::ToInt32(row["id"]), form->Values()); break; }
                    catch (Exception^ ex) { MessageBox::Show(this, ex->Message, "Could not save"); }
                }
                RefreshRecords();
                ReloadPickers();
            } finally {
                delete form;
            }
        } catch (Exception ^ ex) {
            MessageBox::Show(ex->Message);
        }
    }
    void DeleteRecord(Object ^, EventArgs ^) {
        try {
            if (MessageBox::Show("Delete selected record? Linked records may prevent deletion.",
                                 "Confirm", MessageBoxButtons::YesNo) ==
                System::Windows::Forms::DialogResult::Yes) {
                service->DeleteRecord(Convert::ToString(tableBox->SelectedItem),
                                      Convert::ToInt32(Selected(records)["id"]));
                RefreshRecords();
                ReloadPickers();
            }
        } catch (Exception ^ ex) {
            MessageBox::Show(ex->Message);
        }
    }
    void Previous(Object ^, EventArgs ^) {
        try {
            if (page > 0)
                page--;
            RefreshRecords();
        } catch (Exception ^ ex) {
            MessageBox::Show(ex->Message);
        }
    }
    void Next(Object ^, EventArgs ^) {
        try {
            DataTable^ next = service->Records(Convert::ToString(tableBox->SelectedItem), page + 1, searchBox->Text);
            if (next->Rows->Count == 0) { MessageBox::Show("You are on the last page."); return; }
            page++;
            RefreshRecords();
        } catch (Exception ^ ex) {
            MessageBox::Show(ex->Message);
        }
    }
    void Search(Object^, EventArgs^) {
        try { page = 0; RefreshRecords(); }
        catch (Exception^ ex) { MessageBox::Show(this, ex->Message, "Search"); }
    }
    void Reload(Object^, EventArgs^) {
        try { ReloadPickers(); if (role == "admin") RefreshRecords(); }
        catch (Exception^ ex) { MessageBox::Show(this, ex->Message, "Refresh"); }
    }
    void SelectionChanged(Object^, EventArgs^) {
        if (enrollments != nullptr) enrollments->DataSource = nullptr;
    }
    void ChangeOfferingClick(Object^, EventArgs^) {
        try {
            service->ChangeOffering(SelectedEnrollment(), Offering());
            LoadRows(nullptr, nullptr);
            MessageBox::Show("Enrollment updated.");
        } catch (Exception^ ex) { MessageBox::Show(this, ex->Message, "Update enrollment"); }
    }
    static String^ Csv(Object^ value) {
        String^ text = Convert::ToString(value);
        // Escape CSV cells, including spreadsheet formula prefixes in user-entered names.
        String^ prefixes = "=+-@";
        if (text->Length > 0 && prefixes->IndexOf(text[0]) >= 0) text = "'" + text;
        return "\"" + text->Replace("\"", "\"\"") + "\"";
    }
    void ExportReport(Object^, EventArgs^) {
        SaveFileDialog^ dialog = gcnew SaveFileDialog();
        dialog->Filter = "CSV report (*.csv)|*.csv";
        dialog->FileName = "uarms_report.csv";
        try {
            DataTable^ data = dynamic_cast<DataTable^>(reports->DataSource);
            if (data == nullptr) throw gcnew ArgumentException("Load fees or the graduating list first.");
            if (dialog->ShowDialog(this) != System::Windows::Forms::DialogResult::OK) return;
            StringBuilder^ csv = gcnew StringBuilder();
            array<String^>^ header = gcnew array<String^>(data->Columns->Count);
            for (int i=0; i<header->Length; ++i) header[i]=Csv(data->Columns[i]->ColumnName);
            csv->AppendLine(String::Join(",",header));
            for each (DataRow^ row in data->Rows) {
                array<String^>^ fields = gcnew array<String^>(data->Columns->Count);
                for (int i=0; i<fields->Length; ++i) fields[i]=Csv(row[i]);
                csv->AppendLine(String::Join(",",fields));
            }
            File::WriteAllText(dialog->FileName,csv->ToString(),gcnew System::Text::UTF8Encoding(true));
            MessageBox::Show("Report exported.");
        } catch (Exception^ ex) { MessageBox::Show(this,ex->Message,"Export report"); }
        finally { delete dialog; }
    }
    void LoadRows(Object ^, EventArgs ^) {
        try {
            enrollments->DataSource = role == "faculty" ? service->ClassList(Offering())
                                                        : service->Registrations(Student());
        } catch (Exception ^ ex) {
            MessageBox::Show(ex->Message);
        }
    }
    void LoadClass(Object ^, EventArgs ^) {
        try {
            enrollments->DataSource = service->ClassList(Offering());
        } catch (Exception ^ ex) {
            MessageBox::Show(ex->Message);
        }
    }
    void Register(Object ^, EventArgs ^) {
        try {
            service->Register(Student(), Offering());
            LoadRows(nullptr, nullptr);
            MessageBox::Show("Registration saved.");
        } catch (Exception ^ ex) {
            MessageBox::Show(ex->Message);
        }
    }
    void Withdraw(Object ^, EventArgs ^) {
        try {
            if (MessageBox::Show("Withdraw this enrollment?", "Confirm",
                                 MessageBoxButtons::YesNo) ==
                System::Windows::Forms::DialogResult::Yes) {
                service->Withdraw(SelectedEnrollment());
                LoadRows(nullptr, nullptr);
            }
        } catch (Exception ^ ex) {
            MessageBox::Show(ex->Message);
        }
    }
    void SaveGrade(Object ^, EventArgs ^) {
        try {
            service->SaveGrade(SelectedEnrollment(), gradeBox->Text);
            LoadClass(nullptr, nullptr);
            MessageBox::Show("Grade saved.");
        } catch (Exception ^ ex) {
            MessageBox::Show(ex->Message);
        }
    }
    void DeleteGrade(Object ^, EventArgs ^) {
        try {
            if (MessageBox::Show("Delete this grade?", "Confirm", MessageBoxButtons::YesNo) ==
                System::Windows::Forms::DialogResult::Yes) {
                service->DeleteGrade(SelectedEnrollment());
                LoadClass(nullptr, nullptr);
            }
        } catch (Exception ^ ex) {
            MessageBox::Show(ex->Message);
        }
    }
    void Transcript(Object ^, EventArgs ^) {
        try {
            ReportForm ^ form = gcnew ReportForm(service->TranscriptText(Student()));
            try {
                form->ShowDialog();
            } finally {
                delete form;
            }
        } catch (Exception ^ ex) {
            MessageBox::Show(ex->Message);
        }
    }
    void Fees(Object ^, EventArgs ^) {
        try {
            reports->DataSource = service->Fees(Student());
        } catch (Exception ^ ex) {
            MessageBox::Show(ex->Message);
        }
    }
    void Graduating(Object ^, EventArgs ^) {
        try {
            if (programmeBox->SelectedValue == nullptr)
                throw gcnew ArgumentException("Select a programme.");
            reports->DataSource =
                service->Graduating(Convert::ToInt32(programmeBox->SelectedValue));
        } catch (Exception ^ ex) {
            MessageBox::Show(ex->Message);
        }
    }
    void Logout(Object ^, EventArgs ^) {
        Close();
    }

  public:
    MainForm(AcademicService ^ backend) {
        service = backend;
        page = 0;
        role = service->Current->Profile->Role();
        Text = "UARMS | " + service->Current->Profile->Name + " | " + role;
        Width = 1180;
        Height = 720;
        MinimumSize = Drawing::Size(900, 580);
        StartPosition = FormStartPosition::CenterScreen;
        Font = gcnew Drawing::Font("Segoe UI", 10);
        TabControl ^ tabs = gcnew TabControl();
        tabs->Dock = DockStyle::Fill;
        Controls->Add(tabs);
        Button ^ logout = gcnew Button();
        logout->Text = "Log out";
        logout->Dock = DockStyle::Bottom;
        logout->Height = 36;
        logout->Click += gcnew EventHandler(this, &MainForm::Logout);
        Controls->Add(logout);
        if (role == "admin") {
            TabPage ^ tab = gcnew TabPage("Manage records");
            tabs->TabPages->Add(tab);
            FlowLayoutPanel ^ bar = gcnew FlowLayoutPanel();
            records = Grid(tab, bar);
            tableBox = gcnew ComboBox();
            tableBox->DropDownStyle = ComboBoxStyle::DropDownList;
            tableBox->Width = 180;
            for each (String ^ table in service->Tables())
                tableBox->Items->Add(table);
            bar->Controls->Add(tableBox);
            searchBox = gcnew TextBox(); searchBox->Width = 150;
            bar->Controls->Add(searchBox);
            pageLabel = gcnew Label(); pageLabel->AutoSize = true;
            AddButton(bar, "Search", gcnew EventHandler(this, &MainForm::Search));
            AddButton(bar, "Refresh", gcnew EventHandler(this, &MainForm::Reload));
            AddButton(bar, "Add", gcnew EventHandler(this, &MainForm::NewRecord));
            AddButton(bar, "Edit", gcnew EventHandler(this, &MainForm::EditRecord));
            AddButton(bar, "Delete", gcnew EventHandler(this, &MainForm::DeleteRecord));
            AddButton(bar, "Previous", gcnew EventHandler(this, &MainForm::Previous));
            AddButton(bar, "Next", gcnew EventHandler(this, &MainForm::Next));
            bar->Controls->Add(pageLabel);
            tableBox->SelectedIndexChanged += gcnew EventHandler(this, &MainForm::TableChanged);
            tableBox->SelectedIndex = 0;
        }
        TabPage ^ workflow = gcnew TabPage("Registration and grades");
        tabs->TabPages->Add(workflow);
        FlowLayoutPanel ^ actions = gcnew FlowLayoutPanel();
        enrollments = Grid(workflow, actions);
        studentBox = gcnew ComboBox();
        studentBox->DropDownStyle = ComboBoxStyle::DropDownList;
        studentBox->Width = 230;
        if (role == "admin")
            actions->Controls->Add(studentBox);
        offeringBox = gcnew ComboBox();
        offeringBox->DropDownStyle = ComboBoxStyle::DropDownList;
        offeringBox->Width = 240;
        actions->Controls->Add(offeringBox);
        AddButton(actions, "Load registrations", gcnew EventHandler(this, &MainForm::LoadRows));
        if (role != "faculty") {
            AddButton(actions, "Register", gcnew EventHandler(this, &MainForm::Register));
            AddButton(actions, "Withdraw", gcnew EventHandler(this, &MainForm::Withdraw));
            AddButton(actions, "Change offering", gcnew EventHandler(this, &MainForm::ChangeOfferingClick));
        }
        if (role != "student") {
            AddButton(actions, "Class list", gcnew EventHandler(this, &MainForm::LoadClass));
            gradeBox = gcnew ComboBox();
            gradeBox->DropDownStyle = ComboBoxStyle::DropDownList;
            gradeBox->DisplayMember = "letter";
            gradeBox->ValueMember = "letter";
            gradeBox->DataSource = service->GradeScale();
            actions->Controls->Add(gradeBox);
            AddButton(actions, "Save grade", gcnew EventHandler(this, &MainForm::SaveGrade));
            AddButton(actions, "Delete grade", gcnew EventHandler(this, &MainForm::DeleteGrade));
        }
        programmeBox = gcnew ComboBox();
        programmeBox->DropDownStyle = ComboBoxStyle::DropDownList;
        programmeBox->Width = 240;
        if (role != "faculty") {
            TabPage ^ tab = gcnew TabPage("Reports and fees");
            tabs->TabPages->Add(tab);
            FlowLayoutPanel ^ bar = gcnew FlowLayoutPanel();
            reports = Grid(tab, bar);
            Label ^ help = gcnew Label();
            help->AutoSize = true;
            help->Text =
                role == "admin" ? "Uses student selected on Registration tab" : "Your own records";
            bar->Controls->Add(help);
            AddButton(bar, "Transcript", gcnew EventHandler(this, &MainForm::Transcript));
            AddButton(bar, "Fees", gcnew EventHandler(this, &MainForm::Fees));
            AddButton(bar, "Export CSV", gcnew EventHandler(this, &MainForm::ExportReport));
            if (role == "admin") {
                bar->Controls->Add(programmeBox);
                AddButton(bar, "Graduating list", gcnew EventHandler(this, &MainForm::Graduating));
            }
        }
        ReloadPickers();
        studentBox->SelectedIndexChanged += gcnew EventHandler(this, &MainForm::SelectionChanged);
        // Changing target offering must preserve the selected enrollment for Change offering.
        AddButton(actions, "Refresh choices", gcnew EventHandler(this, &MainForm::Reload));
    }
};
public ref class LoginForm : public Form {
  private:
    AcademicService ^ service;
    TextBox ^ username;
    TextBox ^ password;
    void Login(Object ^, EventArgs ^) {
        try {
            if (String::IsNullOrWhiteSpace(username->Text) || String::IsNullOrWhiteSpace(password->Text)) {
                MessageBox::Show("Enter a username and password."); return;
            }
            if (!service->Login(username->Text->Trim(), password->Text)) {
                MessageBox::Show("Incorrect username or password, or account is inactive.");
                password->Clear(); return;
            }
            password->Clear();
            MainForm ^ main = gcnew MainForm(service);
            Hide();
            try {
                main->ShowDialog();
            } finally {
                delete main;
                service->Logout();
                Show();
            }
        } catch (Exception ^ ex) {
            MessageBox::Show(ex->Message);
        }
    }

  public:
    LoginForm(AcademicService ^ backend) {
        service = backend;
        Text = "UARMS - Sign in";
        Width = 430;
        Height = 300;
        StartPosition = FormStartPosition::CenterScreen;
        Font = gcnew Drawing::Font("Segoe UI", 11);
        FlowLayoutPanel ^ box = gcnew FlowLayoutPanel();
        box->Dock = DockStyle::Fill;
        box->FlowDirection = FlowDirection::TopDown;
        box->Padding = System::Windows::Forms::Padding(30);
        Controls->Add(box);
        Label ^ title = gcnew Label();
        title->Text = "University Academic Records";
        title->AutoSize = true;
        box->Controls->Add(title);
        username = gcnew TextBox();
        username->Width = 340;
        box->Controls->Add(username);
        password = gcnew TextBox();
        password->Width = 340;
        password->UseSystemPasswordChar = true;
        box->Controls->Add(password);
        Button ^ login = gcnew Button();
        login->Text = "Sign in";
        login->Width = 340;
        login->Click += gcnew EventHandler(this, &LoginForm::Login);
        box->Controls->Add(login);
        AcceptButton = login;
    }
};
} // namespace UARMS
