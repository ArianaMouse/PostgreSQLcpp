-- Создаем базу данных.
CREATE DATABASE testdb;

-- Пользователь postgres существует или нет.
CREATE USER postgres WITH PASSWORD 'Js73-4G5da';
GRANT ALL PRIVILEGES ON DATABASE testdb TO postgres;