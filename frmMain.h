#pragma once

namespace UARMS {

	using namespace System;
	using namespace System::ComponentModel;
	using namespace System::Collections;
	using namespace System::Windows::Forms;
	using namespace System::Data;
	using namespace System::Drawing;

	/// <summary>
	/// Summary for frmMain
	/// </summary>
	public ref class frmMain : public System::Windows::Forms::Form
	{
	public:
		frmMain(void)
		{
			InitializeComponent();
			//
			//TODO: Add the constructor code here
			//
		}

	protected:
		/// <summary>
		/// Clean up any resources being used.
		/// </summary>
		~frmMain()
		{
			if (components)
			{
				delete components;
			}
		}
	private: System::Windows::Forms::TabControl^ tabMain;
	private: System::Windows::Forms::TabPage^ tabManage;
	private: System::Windows::Forms::TabPage^ tabRegistration;
	private: System::Windows::Forms::Button^ btnLogout;
	private: System::Windows::Forms::TabPage^ tabReports;
	protected:

	protected:



	private:
		/// <summary>
		/// Required designer variable.
		/// </summary>
		System::ComponentModel::Container ^components;

#pragma region Windows Form Designer generated code
		/// <summary>
		/// Required method for Designer support - do not modify
		/// the contents of this method with the code editor.
		/// </summary>
		void InitializeComponent(void)
		{
			this->tabMain = (gcnew System::Windows::Forms::TabControl());
			this->tabManage = (gcnew System::Windows::Forms::TabPage());
			this->tabRegistration = (gcnew System::Windows::Forms::TabPage());
			this->tabReports = (gcnew System::Windows::Forms::TabPage());
			this->btnLogout = (gcnew System::Windows::Forms::Button());
			this->tabMain->SuspendLayout();
			this->tabManage->SuspendLayout();
			this->SuspendLayout();
			// 
			// tabMain
			// 
			this->tabMain->Controls->Add(this->tabManage);
			this->tabMain->Controls->Add(this->tabRegistration);
			this->tabMain->Controls->Add(this->tabReports);
			this->tabMain->Dock = System::Windows::Forms::DockStyle::Fill;
			this->tabMain->Location = System::Drawing::Point(0, 0);
			this->tabMain->Name = L"tabMain";
			this->tabMain->SelectedIndex = 0;
			this->tabMain->Size = System::Drawing::Size(585, 571);
			this->tabMain->TabIndex = 0;
			// 
			// tabManage
			// 
			this->tabManage->Controls->Add(this->btnLogout);
			this->tabManage->Location = System::Drawing::Point(4, 22);
			this->tabManage->Name = L"tabManage";
			this->tabManage->Padding = System::Windows::Forms::Padding(3);
			this->tabManage->Size = System::Drawing::Size(577, 545);
			this->tabManage->TabIndex = 0;
			this->tabManage->Text = L"Manage Records";
			this->tabManage->UseVisualStyleBackColor = true;
			// 
			// tabRegistration
			// 
			this->tabRegistration->Location = System::Drawing::Point(4, 22);
			this->tabRegistration->Name = L"tabRegistration";
			this->tabRegistration->Padding = System::Windows::Forms::Padding(3);
			this->tabRegistration->Size = System::Drawing::Size(577, 545);
			this->tabRegistration->TabIndex = 1;
			this->tabRegistration->Text = L"Registration and Grades";
			this->tabRegistration->UseVisualStyleBackColor = true;
			// 
			// tabReports
			// 
			this->tabReports->Location = System::Drawing::Point(4, 22);
			this->tabReports->Name = L"tabReports";
			this->tabReports->Size = System::Drawing::Size(577, 545);
			this->tabReports->TabIndex = 2;
			this->tabReports->Text = L"Reports and Fees";
			this->tabReports->UseVisualStyleBackColor = true;
			// 
			// btnLogout
			// 
			this->btnLogout->Dock = System::Windows::Forms::DockStyle::Bottom;
			this->btnLogout->Location = System::Drawing::Point(3, 507);
			this->btnLogout->Name = L"btnLogout";
			this->btnLogout->Size = System::Drawing::Size(571, 35);
			this->btnLogout->TabIndex = 0;
			this->btnLogout->Text = L"Log Out";
			this->btnLogout->UseVisualStyleBackColor = true;
			// 
			// frmMain
			// 
			this->AutoScaleDimensions = System::Drawing::SizeF(6, 13);
			this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
			this->ClientSize = System::Drawing::Size(585, 571);
			this->Controls->Add(this->tabMain);
			this->Name = L"frmMain";
			this->StartPosition = System::Windows::Forms::FormStartPosition::CenterScreen;
			this->Text = L"UARMS Dashboard";
			this->tabMain->ResumeLayout(false);
			this->tabManage->ResumeLayout(false);
			this->ResumeLayout(false);

		}
#pragma endregion
	};
}
