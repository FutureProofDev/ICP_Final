CREATE USER IF NOT EXISTS 'uarms_app'@'localhost' IDENTIFIED BY 'DbSample!26';
GRANT SELECT, INSERT, UPDATE, DELETE ON uarms.* TO 'uarms_app'@'localhost';

