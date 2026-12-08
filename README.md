# Smart Disaster Management & Emergency Response System (SDMS)

A Java console application for managing disaster incidents, emergency requests, rescue teams and relief resources.
Data is stored in MySQL; the in-memory structures (linked list, queue, stack) are implemented by hand.

| Feature | Data structure |
|---|---|
| Incident management | Singly linked list |
| Emergency requests | Queue (FIFO) |
| Activity history | Stack (LIFO) |
| Rescue teams, resources, dashboard & reports | MySQL |

## Requirements

- JDK 11 or newer (`javac` and `java` on `PATH`)
- A running MySQL server (8.x)
- Windows (the launcher scripts are `.bat` files; the Java code itself is portable)

The MySQL JDBC driver (`java/lib/mysql-connector-j.jar`) is included.

## Configure the database connection

Edit `db.properties` in the project root:

```
db.host=127.0.0.1
db.port=3306
db.user=root
db.password=
```

If the login fails, the app asks for credentials at startup and saves them here once they work.

## Run

From the project root:

```
java\run.bat
```

This compiles the sources on first use and starts the app. To compile only:

```
java\build.bat
```

Or run it manually:

```
javac -encoding UTF-8 -d java/out java/src/sdms/*.java
java -Dfile.encoding=UTF-8 -cp "java/out;java/lib/mysql-connector-j.jar" sdms.Main
```

On Linux/macOS use `:` instead of `;` in the classpath.

Run the app **from the project root**: it reads `db.properties` and `database/*.sql` from the current folder.

## First run

On first start the app creates the `disaster_management` database from `database/disaster_management.sql`
and loads `database/sample_data.sql`. It also creates the default admin account:

- Username: `admin`
- Password: `admin123`

`reset_mysql.bat` is a helper for resetting a local MySQL instance.

## Project layout

```
database/            schema and sample data
db.properties        MySQL connection settings
java/
  lib/               MySQL Connector/J
  src/sdms/
    Main.java        startup, connection, login
    Db.java          JDBC connection, transactions, first-time setup
    Dao.java         every SQL statement
    Services.java    business logic; keeps the data structures in step with MySQL
    Dsa.java         linked list, queue, stack
    Models.java      Incident, EmergencyRequest, RescueTeam, Resource
    Ui.java          console rendering and input helpers
    Views.java       shared tables and pickers
    Menus.java       incident, request and team menus
    Menus2.java      resource, history and report menus, login, main menu
```
