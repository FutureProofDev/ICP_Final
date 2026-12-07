CREATE DATABASE IF NOT EXISTS uarms CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci;

USE uarms;

CREATE TABLE departments(id INT PRIMARY KEY AUTO_INCREMENT,name VARCHAR(120) NOT NULL UNIQUE) ENGINE=InnoDB;
CREATE TABLE programmes(id INT PRIMARY KEY AUTO_INCREMENT,department_id INT NOT NULL,name VARCHAR(120) NOT NULL UNIQUE,required_credits INT NOT NULL CHECK(required_credits BETWEEN 1 AND 300),minimum_gpa DECIMAL(4,2) NOT NULL CHECK(minimum_gpa BETWEEN 0 AND 4),FOREIGN KEY(department_id) REFERENCES departments(id)) ENGINE=InnoDB;
CREATE TABLE persons(id INT PRIMARY KEY AUTO_INCREMENT,full_name VARCHAR(120) NOT NULL,email VARCHAR(150) NOT NULL UNIQUE,phone VARCHAR(30) NOT NULL,date_of_birth DATE NOT NULL,address VARCHAR(250) NOT NULL) ENGINE=InnoDB;
CREATE TABLE students(id INT PRIMARY KEY AUTO_INCREMENT,person_id INT NOT NULL UNIQUE,student_number VARCHAR(30) NOT NULL UNIQUE,programme_id INT NOT NULL,admission_year INT NOT NULL CHECK(admission_year BETWEEN 1950 AND 2200),FOREIGN KEY(person_id) REFERENCES persons(id),FOREIGN KEY(programme_id) REFERENCES programmes(id)) ENGINE=InnoDB;
CREATE TABLE faculty(id INT PRIMARY KEY AUTO_INCREMENT,person_id INT NOT NULL UNIQUE,staff_number VARCHAR(30) NOT NULL UNIQUE,department_id INT NOT NULL,qualification VARCHAR(120) NOT NULL,FOREIGN KEY(person_id) REFERENCES persons(id),FOREIGN KEY(department_id) REFERENCES departments(id)) ENGINE=InnoDB;
CREATE TABLE admins(id INT PRIMARY KEY AUTO_INCREMENT,person_id INT NOT NULL UNIQUE,staff_number VARCHAR(30) NOT NULL UNIQUE,job_title VARCHAR(120) NOT NULL,FOREIGN KEY(person_id) REFERENCES persons(id)) ENGINE=InnoDB;
CREATE TABLE accounts(id INT PRIMARY KEY AUTO_INCREMENT,person_id INT NOT NULL UNIQUE,username VARCHAR(60) NOT NULL UNIQUE,role VARCHAR(10) NOT NULL CHECK(role IN ('admin','student','faculty')),active INT NOT NULL DEFAULT 1 CHECK(active IN (0,1)),salt VARCHAR(64) NOT NULL,password_hash VARCHAR(64) NOT NULL,FOREIGN KEY(person_id) REFERENCES persons(id)) ENGINE=InnoDB;
CREATE TABLE courses(id INT PRIMARY KEY AUTO_INCREMENT,code VARCHAR(20) NOT NULL UNIQUE,title VARCHAR(150) NOT NULL,credits INT NOT NULL CHECK(credits BETWEEN 1 AND 12),department_id INT NOT NULL,FOREIGN KEY(department_id) REFERENCES departments(id)) ENGINE=InnoDB;
CREATE TABLE semesters(id INT PRIMARY KEY AUTO_INCREMENT,name VARCHAR(60) NOT NULL UNIQUE,registration_open INT NOT NULL CHECK(registration_open IN (0,1))) ENGINE=InnoDB;
CREATE TABLE programme_courses(id INT PRIMARY KEY AUTO_INCREMENT,programme_id INT NOT NULL,course_id INT NOT NULL,required INT NOT NULL CHECK(required IN (0,1)),UNIQUE(programme_id,course_id),FOREIGN KEY(programme_id) REFERENCES programmes(id),FOREIGN KEY(course_id) REFERENCES courses(id)) ENGINE=InnoDB;
CREATE TABLE offerings(id INT PRIMARY KEY AUTO_INCREMENT,course_id INT NOT NULL,semester_id INT NOT NULL,faculty_id INT NOT NULL,capacity INT NOT NULL CHECK(capacity BETWEEN 1 AND 10000),UNIQUE(course_id,semester_id),FOREIGN KEY(course_id) REFERENCES courses(id),FOREIGN KEY(semester_id) REFERENCES semesters(id),FOREIGN KEY(faculty_id) REFERENCES faculty(id)) ENGINE=InnoDB;
CREATE TABLE enrollments(id INT PRIMARY KEY AUTO_INCREMENT,student_id INT NOT NULL,offering_id INT NOT NULL,UNIQUE(student_id,offering_id),FOREIGN KEY(student_id) REFERENCES students(id),FOREIGN KEY(offering_id) REFERENCES offerings(id)) ENGINE=InnoDB;
CREATE TABLE grade_scale(letter VARCHAR(3) PRIMARY KEY,points DECIMAL(4,2) NOT NULL CHECK(points BETWEEN 0 AND 4),passing INT NOT NULL CHECK(passing IN (0,1))) ENGINE=InnoDB;
CREATE TABLE grades(id INT PRIMARY KEY AUTO_INCREMENT,enrollment_id INT NOT NULL UNIQUE,letter VARCHAR(3) NOT NULL,FOREIGN KEY(enrollment_id) REFERENCES enrollments(id),FOREIGN KEY(letter) REFERENCES grade_scale(letter)) ENGINE=InnoDB;
CREATE TABLE fees(id INT PRIMARY KEY AUTO_INCREMENT,student_id INT NOT NULL,semester_id INT NOT NULL,kind VARCHAR(10) NOT NULL CHECK(kind IN ('charge','payment')),amount DECIMAL(12,2) NOT NULL CHECK(amount>0),description VARCHAR(200) NOT NULL,FOREIGN KEY(student_id) REFERENCES students(id),FOREIGN KEY(semester_id) REFERENCES semesters(id)) ENGINE=InnoDB;
CREATE TABLE classifications(id INT PRIMARY KEY AUTO_INCREMENT,label VARCHAR(60) NOT NULL UNIQUE,minimum_gpa DECIMAL(4,2) NOT NULL UNIQUE CHECK(minimum_gpa BETWEEN 0 AND 4)) ENGINE=InnoDB;
CREATE INDEX idx_student_programme ON students(programme_id);
CREATE INDEX idx_name ON persons(full_name);

CREATE INDEX idx_account_role_active ON accounts(role,active);
CREATE INDEX idx_enrollment_offering ON enrollments(offering_id);
