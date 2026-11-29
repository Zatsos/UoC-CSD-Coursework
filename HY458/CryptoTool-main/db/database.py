import sqlite3

DB_NAME = "cryptography.db"

def init_db():
    """Initialize the database and create necessary tables for case management."""
    conn = sqlite3.connect(DB_NAME)
    cursor = conn.cursor()

    # Table to store case metadata
    cursor.execute("""
    CREATE TABLE IF NOT EXISTS cases (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        case_name TEXT UNIQUE NOT NULL,
        created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
    )
    """)

    # Table to store scan results linked to a case
    cursor.execute("""
    CREATE TABLE IF NOT EXISTS scan_results (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        case_id INTEGER,
        filename TEXT,
        file_path TEXT,
        language TEXT,
        vulnerability TEXT,
        risk_level TEXT,
        line_number INTEGER,
        description TEXT,
        FOREIGN KEY (case_id) REFERENCES cases(id) ON DELETE CASCADE
    )
    """)

    conn.commit()
    conn.close()


def fetch_all_results(case_id=None):
    """Fetch scan results from the database, optionally filtered by case_id."""
    conn = sqlite3.connect(DB_NAME)
    cursor = conn.cursor()
    
    if case_id is not None:
        cursor.execute("""
        SELECT filename, file_path, language, vulnerability, risk_level, line_number, description 
        FROM scan_results 
        WHERE case_id = ?
        """, (case_id,))
    else:
        cursor.execute("""
        SELECT filename, file_path, language, vulnerability, risk_level, line_number, description 
        FROM scan_results
        """)
    
    rows = cursor.fetchall()
    conn.close()
    
    results = []
    for row in rows:
        result = {
            "filename": row[0],
            "file_path": row[1],
            "language": row[2],
            "vulnerability": row[3],
            "risk_level": row[4],
            "line_number": row[5],
            "description": row[6]
        }
        results.append(result)
    
    return results


def create_case(case_name):
    """Create a new scan case and return its ID."""
    conn = None
    try:
        conn = sqlite3.connect(DB_NAME, timeout=20)  # Add timeout
        cursor = conn.cursor()
        
        cursor.execute("INSERT INTO cases (case_name) VALUES (?)", (case_name,))
        conn.commit()
        
        case_id = cursor.lastrowid  # Get the ID of the newly created case
        return case_id
    except sqlite3.Error as e:
        print(f"Database error: {e}")  # Debug print
        raise e
    finally:
        if conn:
            conn.close()

def save_scan_results(results, case_id=None):
    """Save scan results to the database, optionally linking them to a case."""
    conn = None
    try:
        conn = sqlite3.connect(DB_NAME, timeout=20)
        cursor = conn.cursor()
        
        for result in results:
            if case_id is not None:
                cursor.execute("""
                INSERT INTO scan_results (case_id, filename, file_path, language, vulnerability, 
                                        risk_level, line_number, description)
                VALUES (?, ?, ?, ?, ?, ?, ?, ?)
                """, (
                    case_id,
                    result["filename"],
                    result["file_path"],
                    result["language"],
                    result["vulnerability"],
                    result["risk_level"],
                    result.get("line_number", None),
                    result.get("description", None)
                ))
            else:
                cursor.execute("""
                INSERT INTO scan_results (filename, file_path, language, vulnerability, 
                                        risk_level, line_number, description)
                VALUES (?, ?, ?, ?, ?, ?, ?)
                """, (
                    result["filename"],
                    result["file_path"],
                    result["language"],
                    result["vulnerability"],
                    result["risk_level"],
                    result.get("line_number", None),
                    result.get("description", None)
                ))
        
        conn.commit()
        print(f"Successfully saved {len(results)} results to database") # Debug print
    except sqlite3.Error as e:
        print(f"Database error: {e}")  # Debug print
        raise e
    finally:
        if conn:
            conn.close()

def load_case(case_name):
    """Load all scan results for a specific case."""
    conn = sqlite3.connect(DB_NAME)
    cursor = conn.cursor()

    cursor.execute("""
    SELECT scan_results.* FROM scan_results
    JOIN cases ON scan_results.case_id = cases.id
    WHERE cases.case_name = ?
    """, (case_name,))
    
    results = cursor.fetchall()
    conn.close()

    return results

def delete_case(case_name):
    """Delete a scan case and all associated results."""
    conn = sqlite3.connect(DB_NAME)
    cursor = conn.cursor()

    cursor.execute("DELETE FROM cases WHERE case_name = ?", (case_name,))
    conn.commit()
    conn.close()

def summarize_cases():
    """Show a summary of all stored cases, including total vulnerabilities per case."""
    conn = sqlite3.connect(DB_NAME)
    cursor = conn.cursor()

    cursor.execute("""
    SELECT cases.case_name, COUNT(scan_results.id) AS total_vulnerabilities
    FROM cases
    LEFT JOIN scan_results ON cases.id = scan_results.case_id
    GROUP BY cases.case_name
    """)
    
    summary = cursor.fetchall()
    conn.close()

    return summary
def clear_database():
    """Clear all contents from the database."""
    conn = None
    try:
        conn = sqlite3.connect(DB_NAME)
        cursor = conn.cursor()
        
        # Disable foreign key check temporarily
        cursor.execute("PRAGMA foreign_keys=OFF")
        
        # Delete all data from all tables
        cursor.execute("DELETE FROM scan_results")
        cursor.execute("DELETE FROM cases")
        
        # Reset the autoincrement counters
        cursor.execute("DELETE FROM sqlite_sequence")
        
        # Re-enable foreign key check
        cursor.execute("PRAGMA foreign_keys=ON")
        
        conn.commit()
        return True
    except sqlite3.Error as e:
        print(f"Error clearing database: {e}")
        return False
    finally:
        if conn:
            conn.close()

def export_database(export_path):
    """Export the database to a backup file."""
    try:
        # Create a new connection to the existing database
        source = sqlite3.connect(DB_NAME)
        # Create a connection to the backup file
        backup = sqlite3.connect(export_path)
        
        # Copy the database contents
        source.backup(backup)
        
        source.close()
        backup.close()
        return True
    except sqlite3.Error as e:
        print(f"Error exporting database: {e}")
        return False

def import_database(import_path):
    """Import a database from a backup file."""
    try:
        # First verify if the import file is a valid SQLite database
        try:
            temp_conn = sqlite3.connect(import_path)
            temp_conn.cursor().execute("SELECT * FROM cases LIMIT 1")
            temp_conn.close()
        except sqlite3.Error:
            raise ValueError("Invalid database file")
        
        # Create a connection to the backup file
        source = sqlite3.connect(import_path)
        # Create a connection to the current database
        destination = sqlite3.connect(DB_NAME)
        
        # Clear current database
        clear_database()
        
        # Copy the backup contents to the current database
        source.backup(destination)
        
        source.close()
        destination.close()
        return True
    except Exception as e:
        print(f"Error importing database: {e}")
        return False