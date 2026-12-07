"""MySQL/MariaDB integration checks. Requires PyMySQL; creates/drops its OWN test DB.
Run: python tests/verify_sql.py --host 127.0.0.1 --port 3306 --user root
Password is read from UARMS_TEST_DB_PASSWORD (or blank for a local test server).
No changes are made to uarms_complete or any existing user database.
"""
from pathlib import Path
import argparse, os, re, json, hashlib, base64, time, threading
from decimal import Decimal
import pymysql

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument('--host',default='127.0.0.1');parser.add_argument('--port',type=int,default=3306)
parser.add_argument('--user',default='root');parser.add_argument('--output',default=str(ROOT/'verification/SQL_Checks.txt'))
args=parser.parse_args()
settings=dict(host=args.host,port=args.port,user=args.user,password=os.environ.get('UARMS_TEST_DB_PASSWORD',''),charset='utf8mb4',autocommit=True)
connection=pymysql.connect(**settings)
db='uarms_test_'+str(time.time_ns())
log=[]
def execute(sql,values=()):
 with connection.cursor() as cur:
  cur.execute(sql,values)
  return cur.fetchall() if cur.description else cur.rowcount
def check(condition,label):
 if not condition: raise AssertionError(label)
 log.append('PASS '+label)
def reject(sql,values,label):
 try: execute(sql,values)
 except pymysql.MySQLError: log.append('PASS '+label)
 else: raise AssertionError(label)
def actual_query(method):
 source=(ROOT/'src/AcademicService.h').read_text()
 segment=source[source.index(method):]
 segment=segment[segment.index('return db->Query(')+len('return db->Query('):]
 segment=segment[:segment.index('gcnew array')]
 sql=''.join(json.loads('"'+m+'"') for m in re.findall(r'"((?:[^"\\]|\\.)*)"',segment))
 return re.sub(r'@p\d+', '%s',sql)
try:
 version=execute('SELECT VERSION()')[0][0]
 log.append('Database: '+version)
 for filename in ['01_schema.sql','02_demo_data.sql']:
  script=(ROOT/'sql'/filename).read_text().replace('uarms_complete',db)
  script=re.sub(r'^\s*--.*$','',script,flags=re.M)
  for statement in script.split(';'):
   if statement.strip(): execute(statement)
 check(len(execute('SHOW TABLES'))==16,'Schema and seed import: all 16 tables created')
 check(execute('SELECT COUNT(*) FROM students')[0][0]==4,'Four student fixtures imported')
 for username,password in [('admin','AdminDemo!26'),('student','StudentDemo!26'),('faculty','FacultyDemo!26'),('ben','StudentDemo!26'),('faculty2','FacultyDemo!26')]:
  salt,expected=execute('SELECT salt,password_hash FROM accounts WHERE username=%s',(username,))[0]
  actual=base64.b64encode(hashlib.pbkdf2_hmac('sha256',password.encode(),base64.b64decode(salt),600000,32)).decode()
  check(actual==expected,'PBKDF2-SHA256 demo hash: '+username)
 graduation=actual_query('DataTable ^ Graduating(')
 rows=execute(graduation,(1,))
 check(len(rows)==1 and rows[0][0]=='DEMO001' and rows[0][2]==Decimal('3.50'),'Actual graduating-list query: Ama only, GPA 3.50')
 check(rows[0][4]=='Second Class Upper (demo)','Graduation classification threshold is applied')
 check(execute("SELECT SUM(CASE WHEN kind='charge' THEN amount ELSE -amount END) FROM fees WHERE student_id=1")[0][0]==Decimal('1500.00'),'Fee charge/payment balance is GHS 1500.00')
 reject('INSERT INTO enrollments(student_id,offering_id) VALUES(1,1)',(),'Duplicate registration rejected by unique key')
 reject('INSERT INTO grades(enrollment_id,letter) VALUES(1,\'A\')',(),'One stored grade per enrollment')
 reject('DELETE FROM courses WHERE id=1',(),'Referenced course deletion restricted')
 reject('DELETE FROM enrollments WHERE id=1',(),'Graded enrollment deletion restricted')
 reject("INSERT INTO fees(student_id,semester_id,kind,amount,description) VALUES(1,1,'charge',-1,'bad')",(),'Negative fee rejected')
 reject("INSERT INTO grades(enrollment_id,letter) VALUES(4,'INVALID')",(),'Unknown grade rejected')
 reject("UPDATE programmes SET minimum_gpa=5 WHERE id=1",(),'Out-of-range GPA rejected')
 # Independently mutate inputs to the exact application report query.
 execute('START TRANSACTION')
 execute('INSERT INTO enrollments(student_id,offering_id) VALUES(1,3)')
 eno=execute('SELECT LAST_INSERT_ID()')[0][0]
 check(len(execute(graduation,(1,)))==0,'Pending result excludes an otherwise qualified student')
 execute("INSERT INTO grades(enrollment_id,letter) VALUES(%s,'A')",(eno,))
 repeated=execute(graduation,(1,))[0]
 check(repeated[3]==6 and repeated[2]==Decimal('3.67'),'Repeated pass counts credits once and all graded attempts in GPA')
 execute("UPDATE grades SET letter='F' WHERE enrollment_id=2")
 check(len(execute(graduation,(1,)))==0,'Missing required-course pass excludes a student')
 execute('ROLLBACK')
 check(len(execute(graduation,(1,)))==1,'Rollback restores original report outcome')
 execute("INSERT INTO departments(name) VALUES('SQL_CHECK_DEPT')")
 dept=execute('SELECT LAST_INSERT_ID()')[0][0]
 execute("UPDATE departments SET name='SQL_CHECK_UPDATED' WHERE id=%s",(dept,))
 check(execute('SELECT name FROM departments WHERE id=%s',(dept,))[0][0]=='SQL_CHECK_UPDATED','Create/read/update persist across statements')
 execute('DELETE FROM departments WHERE id=%s',(dept,))
 check(not execute('SELECT id FROM departments WHERE id=%s',(dept,)),'Unreferenced row can be deleted')
 # Capacity lock: two concurrent requests serialize on the same offering row.
 results=[];errors=[]
 def reserve(student):
  other=pymysql.connect(**settings,database=db)
  try:
   with other.cursor() as cur:
    cur.execute('SET SESSION TRANSACTION ISOLATION LEVEL READ COMMITTED');other.begin()
    cur.execute('SELECT capacity FROM offerings WHERE id=4 FOR UPDATE');cap=cur.fetchone()[0]
    cur.execute('SELECT COUNT(*) FROM enrollments WHERE offering_id=4');count=cur.fetchone()[0]
    if count<cap:
     cur.execute('INSERT INTO enrollments(student_id,offering_id) VALUES(%s,4)',(student,));other.commit();results.append(True)
    else: other.rollback();results.append(False)
  except Exception as e: other.rollback();errors.append(str(e))
  finally: other.close()
 threads=[threading.Thread(target=reserve,args=(i,)) for i in [2,4]]
 for t in threads:t.start()
 for t in threads:t.join(timeout=15)
 check(not errors and sorted(results)==[False,True],'Concurrent capacity check: exactly one seat awarded')
 execute('DELETE FROM enrollments WHERE offering_id=4')
 # Back-end pagination with 10,000 additional students, not a GUI performance claim.
 started=time.monotonic()
 with connection.cursor() as cur:
  cur.executemany('INSERT INTO persons(id,full_name,email,phone,date_of_birth,address) VALUES(%s,%s,%s,\'0\',\'2005-01-01\',\'Test\')',[(100+i,'Scale '+str(i),'scale'+str(i)+'@example.test') for i in range(10000)])
  cur.executemany('INSERT INTO students(person_id,student_number,programme_id,admission_year) VALUES(%s,%s,1,2026)',[(100+i,'SCALE'+str(i)) for i in range(10000)])
 check(execute('SELECT COUNT(*) FROM students')[0][0]==10004,'10,004-student dataset imported')
 check(len(execute('SELECT * FROM students ORDER BY id LIMIT 25 OFFSET 9975'))==25,'Late-page query returns 25 rows on the larger dataset')
 log.append('Dataset creation/query seconds: '+format(time.monotonic()-started,'.3f'))
 log.append('SQL integration checks passed. C++/CLI, ODBC and Windows Forms are NOT executed by this script.')
finally:
 try:execute('ROLLBACK');execute('DROP DATABASE IF EXISTS `'+db+'`')
 finally:
  connection.close();Path(args.output).parent.mkdir(parents=True,exist_ok=True)
  Path(args.output).write_text('\n'.join(log)+'\n')
print('\n'.join(log))
