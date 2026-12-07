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

USE uarms;

START TRANSACTION;
INSERT INTO departments VALUES (1,'Computing'),(2,'Engineering');
INSERT INTO programmes VALUES (1,1,'Demo Computer Science',6,2.00),(2,2,'Demo Engineering',6,2.00);
INSERT INTO persons VALUES
(1,'Ama Demo','ama@example.test','0200000001','2005-01-01','Demo address'),
(2,'Kojo Lecturer','kojo@example.test','0200000002','1980-01-01','Demo office'),
(3,'Esi Registrar','esi@example.test','0200000003','1990-01-01','Demo office'),
(4,'Ben Pending','ben@example.test','0200000004','2005-02-01','Demo address'),
(5,'Cara Repeat','cara@example.test','0200000005','2005-03-01','Demo address'),
(6,'Dan New','dan@example.test','0200000006','2005-04-01','Demo address'),
(7,'Abena Lecturer','abena@example.test','0200000007','1981-01-01','Demo office');
INSERT INTO students VALUES (1,1,'DEMO001',1,2026),(2,4,'DEMO002',1,2026),(3,5,'DEMO003',1,2026),(4,6,'DEMO004',1,2026);
INSERT INTO faculty VALUES (1,2,'FAC001',1,'PhD'),(2,7,'FAC002',1,'MSc');
INSERT INTO admins VALUES (1,3,'ADM001','Registrar');
INSERT INTO courses VALUES (1,'CS101','Programming',3,1),(2,'CS102','Databases',3,1),(3,'ENG101','Circuits',3,2);
INSERT INTO semesters VALUES (1,'2026 Semester 1',1),(2,'2026 Semester 2',1),(3,'Closed Semester',0);
INSERT INTO programme_courses VALUES (1,1,1,1),(2,1,2,1),(3,2,3,1);
INSERT INTO offerings VALUES (1,1,1,1,30),(2,2,1,1,30),(3,1,2,1,30),(4,2,2,2,1),(5,3,2,2,30),(6,1,3,1,30);
INSERT INTO enrollments VALUES (1,1,1),(2,1,2),(3,2,1),(4,2,2),(5,3,1),(6,3,2);
INSERT INTO grade_scale VALUES ('A',4,1),('B+',3.5,1),('B',3,1),('C+',2.5,1),('C',2,1),('D',1,1),('F',0,0);
INSERT INTO grades VALUES (1,1,'A'),(2,2,'B'),(3,3,'A'),(4,5,'F'),(5,6,'C');
INSERT INTO fees VALUES (1,1,1,'charge',5000,'Demo tuition'),(2,1,1,'payment',3500,'Demo payment');
INSERT INTO classifications VALUES (1,'First Class (demo)',3.60),(2,'Second Class Upper (demo)',3.00),(3,'Second Class Lower (demo)',2.50),(4,'Pass (demo)',2.00);
INSERT INTO accounts(id,person_id,username,role,active,salt,password_hash) VALUES(1,3,'admin','admin',1,'sbowyAcJAoWTUIuKqfv0dg==','d7TBpIxvXAxoXtUC0SUlc0PXUZqB4I9z38f0gusgg/4=');
INSERT INTO accounts(id,person_id,username,role,active,salt,password_hash) VALUES(2,1,'student','student',1,'4otusAFkIPzRhWezyn/7gg==','0Ownjai1E4og6Zwi7zDcNfpauW+y7X5yabmXxcVOHiM=');
INSERT INTO accounts(id,person_id,username,role,active,salt,password_hash) VALUES(3,2,'faculty','faculty',1,'35h5+fwSRib9Bn6TtL7Xow==','wi1cMo9ZH2iYLqx3n3fgUT5VLJE9Habt3769ijAEA/I=');
INSERT INTO accounts(id,person_id,username,role,active,salt,password_hash) VALUES(4,4,'ben','student',1,'84NxBMZWQkETQcAssTW2hg==','e2ATLDC+l/1mlHQmFVpX0GmTQkR27iXrvkKx2IA3mTU=');
INSERT INTO accounts(id,person_id,username,role,active,salt,password_hash) VALUES(5,7,'faculty2','faculty',1,'sXNroJFlYJLiINrsy5dvMw==','V0AkivlFWVnaE8z06fJ1ME3ijGQmNqVWxfnwKJZyjjQ=');
COMMIT;
