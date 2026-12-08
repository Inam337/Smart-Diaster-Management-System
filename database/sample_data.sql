-- Sample data, loaded only when the database is created for the first time.
USE disaster_management;

INSERT INTO incidents (disaster_type, location, severity, description, status) VALUES
('Flood',      'Riverside Colony, Sector 4', 'Critical', 'River overflow - about 200 families stranded', 'In Progress'),
('Fire',       'Central Market, Main Street', 'High',     'Fire in the cloth market, spreading to nearby shops', 'Reported'),
('Earthquake', 'Hill View Town',              'Medium',   'Moderate tremor, several damaged buildings', 'Completed'),
('Accident',   'Highway-9, Km 42',            'Medium',   'Multi-vehicle collision, injuries reported', 'Reported'),
('Flood',      'Lakeside Village',            'High',     'Lake water entering low-lying houses', 'Reported'),
('Fire',       'Old Town Warehouse',          'Medium',   'Warehouse fire, brought under control', 'Completed');

INSERT INTO rescue_teams (team_name, contact, availability) VALUES
('Alpha Rescue Unit',   '0300-1111111', 'Busy'),
('Bravo Fire Brigade',  '0300-2222222', 'Available'),
('Charlie Medical Squad','0300-3333333','Available'),
('Delta Flood Response','0300-4444444', 'Off Duty'),
('Echo Search Team',    '0300-5555555', 'Available');

INSERT INTO team_assignments (incident_id, team_id, status, assigned_at, completed_at) VALUES
(101, 1, 'Active',    DATE_SUB(NOW(), INTERVAL 3 HOUR), NULL),
(103, 3, 'Completed', DATE_SUB(NOW(), INTERVAL 2 DAY),  DATE_SUB(NOW(), INTERVAL 46 HOUR)),
(106, 2, 'Completed', DATE_SUB(NOW(), INTERVAL 1 DAY),  DATE_SUB(NOW(), INTERVAL 22 HOUR));

INSERT INTO emergency_requests (victim_name, contact, location, incident_id, status, processed_at) VALUES
('Bilal Khan',  '0311-0000001', 'Riverside Colony, House 12', 101, 'Processed', NOW()),
('Ali Raza',    '0311-1234567', 'Riverside Colony, Street 3', 101, 'Pending', NULL),
('Ahmed Hassan','0322-7654321', 'Central Market, Shop 45',    102, 'Pending', NULL),
('Sara Malik',  '0333-9876543', 'Highway-9, Km 42',           104, 'Pending', NULL);

INSERT INTO resources (resource_name, category, quantity, unit) VALUES
('Food Packages',     'Food',      500,  'packs'),
('Drinking Water',    'Food',      1200, 'bottles'),
('Medical Kits',      'Medicine',  150,  'kits'),
('Paracetamol Strips','Medicine',  15,   'strips'),
('Life Jackets',      'Equipment', 80,   'pieces'),
('Rescue Boats',      'Equipment', 6,    'boats'),
('Tents',             'Equipment', 40,   'pieces'),
('Fire Extinguishers','Equipment', 25,   'pieces');

INSERT INTO activity_history (activity_description, activity_date, incident_id) VALUES
('Incident #103 registered: Earthquake at Hill View Town [Medium]', DATE_SUB(NOW(), INTERVAL 2 DAY), 103),
('Operation completed for Incident #103',                           DATE_SUB(NOW(), INTERVAL 46 HOUR), 103),
('Incident #106 registered: Fire at Old Town Warehouse [Medium]',   DATE_SUB(NOW(), INTERVAL 1 DAY), 106),
('Operation completed for Incident #106',                           DATE_SUB(NOW(), INTERVAL 22 HOUR), 106),
('Incident #101 registered: Flood at Riverside Colony, Sector 4 [Critical]', DATE_SUB(NOW(), INTERVAL 4 HOUR), 101),
('Rescue team Alpha Rescue Unit assigned to Incident #101',         DATE_SUB(NOW(), INTERVAL 3 HOUR), 101);
