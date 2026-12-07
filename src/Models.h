#pragma once
// VLAD: C++/CLI domain classes. ^ means a managed handle; gcnew creates a managed object.
using namespace System;
using namespace System::Collections::Generic;
namespace UARMS {
public ref class Person abstract {
  protected:
    int personId;
    String ^ fullName;
    String ^ email;

  public:
    property String^ Phone;
    property DateTime DateOfBirth;
    property String^ Address;
    Person(int id, String ^ name, String ^ mail) {
        personId = id;
        fullName = name;
        email = mail;
    }
    property int Id {
        int get() {
            return personId;
        }
    }
    property String ^ Name {
        String ^ get() {
            return fullName;
        }
    }
    virtual String ^ Role() = 0;
};
public ref class Student : public Person {
  public:
    property int StudentId;
    property int ProgrammeId;
    property String ^ StudentNumber;
    property int AdmissionYear;
    Student(int person, int student, String ^ name, String ^ mail, int programme, String ^ number)
        : Person(person, name, mail) {
        StudentId = student;
        ProgrammeId = programme;
        StudentNumber = number;
    }
    virtual String ^ Role() override {
        return "student";
    }
};
public ref class Faculty : public Person {
  public:
    property String^ StaffNumber;
    property String^ Qualification;
    property int FacultyId;
    property int DepartmentId;
    Faculty(int person, int staff, String ^ name, String ^ mail, int department)
        : Person(person, name, mail) {
        FacultyId = staff;
        DepartmentId = department;
    }
    virtual String ^ Role() override {
        return "faculty";
    }
};
public ref class Admin : public Person {
  public:
    property String^ StaffNumber;
    property int AdminId;
    property String ^ JobTitle;
    Admin(int person, int staff, String ^ name, String ^ mail, String ^ title)
        : Person(person, name, mail) {
        AdminId = staff;
        JobTitle = title;
    }
    virtual String ^ Role() override {
        return "admin";
    }
};
public ref class Department {
  public:
    property int Id;
    property String ^ Name;
};
public ref class Programme {
  public:
    property int Id;
    property int DepartmentId;
    property String ^ Name;
    property int RequiredCredits;
    property double MinimumGpa;
};
public ref class Course {
  public:
    property int DepartmentId;
    property int Id;
    property String ^ Code;
    property String ^ Title;
    property int Credits;
};
public ref class Semester {
  public:
    property int Id;
    property String ^ Name;
    property bool RegistrationOpen;
};
public ref class CourseOffering {
  public:
    property int Id;
    property int CourseId;
    property int SemesterId;
    property String^ StaffNumber;
    property String^ Qualification;
    property int FacultyId;
    property int Capacity;
};
public ref class Enrollment {
  public:
    property int Id;
    property int StudentId;
    property int OfferingId;
};
public ref class Grade {
  public:
    property Course ^ Subject;
    property String ^ Letter;
    property double Points;
    property bool Passing;
};
public ref class FeeRecord {
  public:
    property int Id;
    property int StudentId;
    property int SemesterId;
    property Decimal Amount;
    property String^ Description;
    property String ^ Kind;
};
public ref class Transcript {
  private:
    List<Grade ^> ^ results;

  public:
    Transcript() {
        results = gcnew List<Grade ^>();
    }
    void Add(Grade ^ grade) {
        results->Add(grade);
    }
    double Gpa() {
        double weighted = 0;
        int credits = 0;
        for each (Grade ^ grade in results) {
            weighted += grade->Points * grade->Subject->Credits;
            credits += grade->Subject->Credits;
        }
        return credits ? weighted / credits : 0;
    }
    int PassedCredits() {
        HashSet<int> ^ seen = gcnew HashSet<int>();
        int credits = 0;
        for each (Grade ^ grade in results)
            if (grade->Passing && seen->Add(grade->Subject->Id))
                credits += grade->Subject->Credits;
        return credits;
    }
};
public ref class Session {
  public:
    property int AccountId;
    property Person ^ Profile;
};
} // namespace UARMS
