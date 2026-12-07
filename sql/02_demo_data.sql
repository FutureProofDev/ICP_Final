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
