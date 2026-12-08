-- Smart Disaster Management System (SDMS) - schema
-- Executed automatically by the application on first start (idempotent).

CREATE DATABASE IF NOT EXISTS disaster_management;
USE disaster_management;

CREATE TABLE IF NOT EXISTS admins (
    admin_id      INT AUTO_INCREMENT PRIMARY KEY,
    username      VARCHAR(50)  NOT NULL UNIQUE,
    password_hash CHAR(64)     NOT NULL,
    full_name     VARCHAR(100) NOT NULL
);

CREATE TABLE IF NOT EXISTS incidents (
    incident_id   INT AUTO_INCREMENT PRIMARY KEY,
    disaster_type ENUM('Flood','Fire','Earthquake','Accident') NOT NULL,
    location      VARCHAR(150) NOT NULL,
    severity      ENUM('Low','Medium','High','Critical') NOT NULL,
    description   VARCHAR(500),
    status        ENUM('Reported','In Progress','Completed') NOT NULL DEFAULT 'Reported',
    reported_at   TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP
) AUTO_INCREMENT = 101;

CREATE TABLE IF NOT EXISTS emergency_requests (
    request_id   INT AUTO_INCREMENT PRIMARY KEY,
    victim_name  VARCHAR(100) NOT NULL,
    contact      VARCHAR(20)  NOT NULL,
    location     VARCHAR(150) NOT NULL,
    incident_id  INT NULL,
    status       ENUM('Pending','Processed') NOT NULL DEFAULT 'Pending',
    created_at   TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    processed_at TIMESTAMP NULL,
    FOREIGN KEY (incident_id) REFERENCES incidents(incident_id) ON DELETE SET NULL
) AUTO_INCREMENT = 1001;

CREATE TABLE IF NOT EXISTS rescue_teams (
    team_id      INT AUTO_INCREMENT PRIMARY KEY,
    team_name    VARCHAR(100) NOT NULL UNIQUE,
    contact      VARCHAR(20)  NOT NULL,
    availability ENUM('Available','Busy','Off Duty') NOT NULL DEFAULT 'Available'
);

CREATE TABLE IF NOT EXISTS resources (
    resource_id   INT AUTO_INCREMENT PRIMARY KEY,
    resource_name VARCHAR(100) NOT NULL UNIQUE,
    category      ENUM('Food','Medicine','Equipment') NOT NULL,
    quantity      INT NOT NULL CHECK (quantity >= 0),
    unit          VARCHAR(30) NOT NULL
);

CREATE TABLE IF NOT EXISTS team_assignments (
    assignment_id INT AUTO_INCREMENT PRIMARY KEY,
    incident_id   INT NOT NULL,
    team_id       INT NOT NULL,
    status        ENUM('Active','Completed') NOT NULL DEFAULT 'Active',
    assigned_at   TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    completed_at  TIMESTAMP NULL,
    FOREIGN KEY (incident_id) REFERENCES incidents(incident_id) ON DELETE CASCADE,
    FOREIGN KEY (team_id)     REFERENCES rescue_teams(team_id)  ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS resource_allocations (
    allocation_id INT AUTO_INCREMENT PRIMARY KEY,
    resource_id   INT NOT NULL,
    incident_id   INT NOT NULL,
    quantity      INT NOT NULL,
    allocated_at  TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (resource_id) REFERENCES resources(resource_id) ON DELETE CASCADE,
    FOREIGN KEY (incident_id) REFERENCES incidents(incident_id) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS activity_history (
    activity_id          INT AUTO_INCREMENT PRIMARY KEY,
    activity_description VARCHAR(255) NOT NULL,
    activity_date        TIMESTAMP NOT NULL DEFAULT CURRENT_TIMESTAMP,
    incident_id          INT NULL,
    FOREIGN KEY (incident_id) REFERENCES incidents(incident_id) ON DELETE SET NULL
);
