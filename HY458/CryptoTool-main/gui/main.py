import os
import tkinter as tk
from tkinter import filedialog, messagebox, ttk
from scanner.scanner import scan_folder
from migration_simulator import simulate_migration  # Import the migration simulator
from migration_simulator import identify_manual_changes
import sqlite3
from db.database import DB_NAME
from db.database import init_db, save_scan_results, fetch_all_results, create_case, clear_database, export_database, import_database
import subprocess
from tkinter import filedialog

# Initialize database
init_db()

class CryptoInventoryTool:
    def __init__(self, root):
        self.current_case_id = None
        self.current_case_name = None
        self.root = root
        self.root.title("Cryptographic Inventory Tool")
        self.root.geometry("900x600")

    # Create canvas and scrollbar
        self.canvas = tk.Canvas(self.root)
        self.scrollbar = ttk.Scrollbar(self.root, orient="vertical", command=self.canvas.yview)
        self.scrollable_frame = ttk.Frame(self.canvas)

        self.scrollable_frame.bind(
            "<Configure>",
            lambda e: self.canvas.configure(scrollregion=self.canvas.bbox("all"))
        )

        self.canvas.create_window((0, 0), window=self.scrollable_frame, anchor="nw")
        self.canvas.configure(yscrollcommand=self.scrollbar.set)

    # Pack the canvas and scrollbar
        self.canvas.pack(side="left", fill="both", expand=True)
        self.scrollbar.pack(side="right", fill="y")

    # Create results frame first
        results_frame = tk.Frame(self.scrollable_frame)
        results_frame.pack(fill="both", expand=True, padx=10, pady=10)

        v_scrollbar = ttk.Scrollbar(results_frame, orient="vertical")
        v_scrollbar.pack(side="right", fill="y")

        h_scrollbar = ttk.Scrollbar(results_frame, orient="horizontal")
        h_scrollbar.pack(side="bottom", fill="x")

    # Create tree widget
        self.tree = ttk.Treeview(
            results_frame,
            columns=("File Name", "Language", "Vulnerability", "Risk Level", "Line Number", "Description"),
            show="headings",
            yscrollcommand=v_scrollbar.set,
            xscrollcommand=h_scrollbar.set
        )
        self.tree.heading("File Name", text="File Name")
        self.tree.heading("Language", text="Language")
        self.tree.heading("Vulnerability", text="Vulnerability")
        self.tree.heading("Risk Level", text="Risk Level")
        self.tree.heading("Line Number", text="Line Number")
        self.tree.heading("Description", text="Description")
        self.tree.column("File Name", width=200)
        self.tree.column("Language", width=100)
        self.tree.column("Vulnerability", width=150)
        self.tree.column("Risk Level", width=100)
        self.tree.column("Line Number", width=80)
        self.tree.column("Description", width=500)
        self.tree.pack(fill="both", expand=True)

        v_scrollbar.config(command=self.tree.yview)
        h_scrollbar.config(command=self.tree.xview)

    # Folder selection
        self.folder_label = tk.Label(self.scrollable_frame, text="Selected Folder: None", anchor="w")
        self.folder_label.pack(fill="x", padx=10, pady=5)

        self.select_button = tk.Button(self.scrollable_frame, 
                                       text="Select Folder", 
                                       command=self.select_folder)
        self.select_button.pack(pady=5)

    # Scan button
        self.scan_button = tk.Button(self.scrollable_frame, text="Start Scan", command=self.start_scan)
        self.scan_button.pack(pady=10)

    # Progress bar
        self.progress_var = tk.IntVar()
        self.progress_bar = ttk.Progressbar(self.scrollable_frame, orient="horizontal", length=400, mode="determinate",
                                      variable=self.progress_var, maximum=100)
        self.progress_bar.pack(pady=5)

    # Export button
        self.export_button = tk.Button(self.scrollable_frame, text="Export Results", command=self.export_results)
        self.export_button.pack(pady=5)

    # Migration simulation button
        self.migration_button = tk.Button(self.scrollable_frame, text="Simulate Migration", command=self.simulate_migration)
        self.migration_button.pack(pady=5)

    # Manual changes button
        self.manual_changes_button = tk.Button(self.scrollable_frame, text="Show Manual Changes", 
                                         command=self.show_manual_changes_window)
        self.manual_changes_button.pack(pady=5)

    # Case Management Frame
        case_frame = ttk.LabelFrame(self.scrollable_frame, text="Case Management")
        case_frame.pack(fill="x", padx=10, pady=5)

        ttk.Button(case_frame, text="Create New Case", command=self.create_new_case).pack(side="left", padx=5, pady=5)
        ttk.Button(case_frame, text="Load Case", command=self.load_case).pack(side="left", padx=5, pady=5)
        ttk.Button(case_frame, text="Delete Case", command=self.delete_case).pack(side="left", padx=5, pady=5)
        ttk.Button(case_frame, text="Show Cases Summary", command=self.show_cases_summary).pack(side="left", padx=5, pady=5)

        stats_frame = ttk.LabelFrame(self.scrollable_frame, text="Statistics")
        stats_frame.pack(fill="x", padx=10, pady=5)
        ttk.Button(stats_frame, text="View Statistics", command=self.show_statistics).pack(side="left", padx=5, pady=5)

    # Database Management Frame
        db_frame = ttk.LabelFrame(self.scrollable_frame, text="Database Management")
        db_frame.pack(fill="x", padx=10, pady=5)
    
        ttk.Button(db_frame, text="Clear Database", command=self.clear_database_prompt).pack(side="left", padx=5, pady=5)
        ttk.Button(db_frame, text="Export Database", command=self.export_database_prompt).pack(side="left", padx=5, pady=5)
        ttk.Button(db_frame, text="Import Database", command=self.import_database_prompt).pack(side="left", padx=5, pady=5)

    # Bind double-click to view details
        self.tree.bind("<Double-1>", self.on_row_click)
    def select_folder(self):
        """Opens a dialog for folder selection."""
        folder_path = filedialog.askdirectory()
        if folder_path:
            self.folder_label.config(text=f"Selected Folder: {folder_path}")
        else:
            self.folder_label.config(text="Selected Folder: None")

    def start_scan(self):
        folder = self.folder_label.cget("text").replace("Selected Folder: ", "")
        if not folder or folder == "None":
            messagebox.showerror("Error", "Please select a folder first.")
            return

        try:
            self.progress_var.set(0)
            self.root.update_idletasks()

            scan_results = scan_folder(folder, self.progress_var)

            if scan_results:
                save_scan_results(scan_results)  # No case_id for regular scans
                self.display_results(scan_results)
                summary = self.generate_summary(scan_results)
                messagebox.showinfo("Scan Complete", f"Scan completed.\n\n{summary}")
            else:
                messagebox.showinfo("Scan Complete", "No vulnerabilities found.")
        except Exception as e:
            messagebox.showerror("Error", f"An error occurred during the scan: {e}")

    def simulate_migration(self):
        try:
            if self.current_case_id is None:
                messagebox.showinfo("Info", "Please load a case first before simulating migration.")
                return

            folder = self.folder_label.cget("text").replace("Selected Folder: ", "")
            if not folder or folder == "None":
                messagebox.showerror("Error", "Please select a folder first.")
                return

        # Fetch results only for the current case
            results = fetch_all_results(self.current_case_id)
            if not results:
                messagebox.showinfo("No Vulnerabilities", f"No vulnerabilities found in case '{self.current_case_name}'.")
                return

        # Pass results to simulate_migration function
            stats = simulate_migration(results)

        # Show statistics in a popup
            fixed_files = stats["fixed_files"]
            fixed_files_str = "\n".join(fixed_files) if fixed_files else "No files automatically fixed."

        # Save fixed files to a log file
            if fixed_files:
                log_file_path = os.path.join(folder, f"fixed_files_{self.current_case_name}.log")
                with open(log_file_path, "w", encoding="utf-8") as log_file:
                    log_file.write(f"Automatically Fixed Files for Case '{self.current_case_name}':\n")
                    log_file.write("\n".join(fixed_files))
                print(f"Automatically fixed files saved to: {log_file_path}")

            messagebox.showinfo(
                "Migration Simulation Results",
                f"Migration Simulation Complete for Case '{self.current_case_name}':\n\n"
                f"Total Vulnerable Files: {stats['total_vulnerable_files']}\n"
                f"Automatically Fixed Files: {stats['automatically_fixed']}\n"
                f"Pending Manual Fixes: {stats['pending_manual_fixes']}\n\n"
                f"Automatically Fixed Files:\n{fixed_files_str}"
            )

        # Refresh the display to show updated results
            results = fetch_all_results(self.current_case_id)
            self.clear_display()
            self.display_results(results)

        except Exception as e:
            messagebox.showerror("Error", f"Failed to simulate migration: {str(e)}")

    def display_results(self, results):
        for item in self.tree.get_children():
            self.tree.delete(item)

        for result in results:
            self.tree.insert("", "end", values=(
                result["filename"],
                result["language"],
                result["vulnerability"],
                result["risk_level"],
                result.get("line_number", "N/A"),
                result.get("description", "No description provided.")
            ))

    def on_row_click(self, event):
        selected_item = self.tree.focus()
        if selected_item:
            values = self.tree.item(selected_item, "values")
            details = (
                f"File: {values[0]}\n"
                f"Language: {values[1]}\n"
                f"Vulnerability: {values[2]}\n"
                f"Risk Level: {values[3]}\n"
                f"Line Number: {values[4]}\n"
                f"Description: {values[5]}"
            )
            messagebox.showinfo("Vulnerability Details", details)

    def export_results(self):
        file_path = filedialog.asksaveasfilename(defaultextension=".csv",
                                                 filetypes=[("CSV files", "*.csv")])
        if not file_path:
            return

        try:
            results = fetch_all_results()
            with open(file_path, mode="w", newline="") as file:
                import csv
                writer = csv.writer(file)
                writer.writerow(["File Name", "Language", "Vulnerability", "Risk Level", "Line Number", "Description", "Suggestion"])
                for result in results:
                    suggestion = self.get_fix_suggestion(result["vulnerability"])
                    writer.writerow([
                        result["filename"],
                        result["language"],
                        result["vulnerability"],
                        result["risk_level"],
                        result["line_number"] if result["line_number"] else "N/A",
                        result["description"] if result["description"] else "No description provided.",
                        suggestion
                    ])

            messagebox.showinfo("Export Complete", f"Results exported to {file_path}")
        except Exception as e:
            messagebox.showerror("Error", f"Failed to export results: {e}")

    def get_fix_suggestion(self, vulnerability):
        suggestions = {
            "Weak DES Usage": "Replace DES with AES-256 for secure encryption.",
            "MD5 Usage": "Use SHA-256 or stronger hashing algorithms.",
            "SHA-1 Usage": "Migrate to SHA-256 or SHA-3 for better security.",
            "RSA-512 Usage": "Use RSA with at least a 2048-bit key size.",
            "Insecure AES Mode (ECB)": "Switch to AES-GCM or AES-CBC for secure encryption.",
            "Missing Salting in Password Hashing": "Use PBKDF2, bcrypt, or Argon2 with proper salting."
        }
        return suggestions.get(vulnerability, "No specific suggestion available.")
    
    def generate_summary(self, results):
        total_files = len(set(result["filename"] for result in results))
        total_vulnerabilities = len(results)
        vulnerabilities_by_type = {}
        severity_levels = {"High": 0, "Medium": 0, "Low": 0}

        for result in results:
            vulnerability = result["vulnerability"]
            risk_level = result["risk_level"]

            if vulnerability in vulnerabilities_by_type:
                vulnerabilities_by_type[vulnerability] += 1
            else:
                vulnerabilities_by_type[vulnerability] = 1

            if risk_level in severity_levels:
                severity_levels[risk_level] += 1

        summary = f"Total Files Scanned: {total_files}\n"
        summary += f"Total Vulnerabilities Detected: {total_vulnerabilities}\n\n"
        summary += "Vulnerabilities by Type:\n"
        for vulnerability, count in vulnerabilities_by_type.items():
            summary += f"  - {vulnerability}: {count}\n"
        summary += "\nSeverity Levels:\n"
        for level, count in severity_levels.items():
            summary += f"  - {level}: {count}\n"

        return summary
    def show_manual_changes_window(self):
        """Creates a new window to display files needing manual changes."""
        try:
            results = fetch_all_results()
            manual_changes = identify_manual_changes(results)
        
            if not manual_changes:
                messagebox.showinfo("Manual Changes", "No manual changes required!")
                return
        
        # Create new window
            change_window = tk.Toplevel(self.root)
            change_window.title("Manual Changes Required")
            change_window.geometry("800x600")
        
        # Create main frame with scrollbar
            main_frame = ttk.Frame(change_window)
            main_frame.pack(fill="both", expand=True, padx=10, pady=10)
        
        # Add a canvas and scrollbar
            canvas = tk.Canvas(main_frame)
            scrollbar = ttk.Scrollbar(main_frame, orient="vertical", command=canvas.yview)
            scrollable_frame = ttk.Frame(canvas)
        
            scrollable_frame.bind(
                "<Configure>",
                lambda e: canvas.configure(scrollregion=canvas.bbox("all"))
            )
        
            canvas.create_window((0, 0), window=scrollable_frame, anchor="nw")
            canvas.configure(yscrollcommand=scrollbar.set)
        
        # Add header
            header_label = ttk.Label(
                scrollable_frame,
                text="Files Requiring Manual Changes",
                font=("Arial", 12, "bold")
            )
            header_label.pack(pady=10)
        
        # Add each file that needs changes
            for change in manual_changes:
                file_frame = ttk.Frame(scrollable_frame)
                file_frame.pack(fill="x", pady=5, padx=5)
            
            # File path and line number
                ttk.Label(
                    file_frame,
                    text=f"File: {change['file_path']}",
                    font=("Arial", 10, "bold")
                ).pack(anchor="w")
            
                ttk.Label(
                    file_frame,
                    text=f"Line Number: {change['line_number']}"
                ).pack(anchor="w")
            
            # Vulnerability details
                ttk.Label(
                    file_frame,
                    text=f"Vulnerability: {change['vulnerability']}",
                    foreground="red"
                ).pack(anchor="w")
            
            # Reason for manual change
                ttk.Label(
                    file_frame,
                    text=f"Reason: {change['reason']}"
                ).pack(anchor="w")
            
            # Suggestion
                ttk.Label(
                    file_frame,
                    text=f"Suggestion: {change['suggestion']}",
                    foreground="green"
                ).pack(anchor="w")
            
            # Add separator
                ttk.Separator(file_frame, orient="horizontal").pack(fill="x", pady=5)
            
            # Add button to open file
                ttk.Button(
                    file_frame,
                    text="Open File",
                    command=lambda path=change['file_path'], line=change['line_number']: 
                        self.open_file_at_line(path, line)
                ).pack(anchor="w")
        
        # Pack the canvas and scrollbar
            canvas.pack(side="left", fill="both", expand=True)
            scrollbar.pack(side="right", fill="y")
        except Exception as e:
            messagebox.showerror("Error", f"Failed to show manual changes: {e}")

    def open_file_at_line(self, file_path, line_number):
        """Opens the specified file at the given line number in the default text editor."""
        try:
            # Convert any potential relative path to absolute path
            abs_path = os.path.abspath(file_path)
        
        # Try to open with VS Code if available
            try:
                subprocess.Popen(['code', '--goto', f"{abs_path}:{line_number}"])
                print(f"Opening {abs_path} at line {line_number}")  # Debug output
            except FileNotFoundError:
            # VS Code not found, try notepad++ for Windows
                try:
                    subprocess.Popen(['notepad++.exe', '-n' + str(line_number), abs_path])
                    print(f"Opening with Notepad++ {abs_path} at line {line_number}")  # Debug output
                except FileNotFoundError:
                # If neither VS Code nor Notepad++ is available, use default system editor
                    if os.name == 'nt':  # Windows
                        os.startfile(abs_path)
                    else:  # Linux/Mac
                        subprocess.Popen(['xdg-open', abs_path])
                    print(f"Opening with default editor {abs_path}")  # Debug output
        except Exception as e:
            messagebox.showerror("Error", f"Failed to open file: {e}")
            print(f"Error opening file: {e}")  # Debug output
    def create_new_case(self):
        dialog = tk.Toplevel(self.root)
        dialog.title("Create New Case")
        dialog.geometry("300x120")

        ttk.Label(dialog, text="Enter Case Name:").pack(pady=5)
        case_name_entry = ttk.Entry(dialog, width=40)
        case_name_entry.pack(pady=5)

        def submit():
            try:
                case_name = case_name_entry.get().strip()
                if not case_name:
                    messagebox.showerror("Error", "Please enter a case name")
                    return

                folder = self.folder_label.cget("text").replace("Selected Folder: ", "")
                if not folder or folder == "None":
                    messagebox.showerror("Error", "Please select a folder first")
                    return
           
                self.clear_display()
                case_id = create_case(case_name)
                scan_results = scan_folder(folder, self.progress_var)
           
                if scan_results:
                    save_scan_results(scan_results, case_id)
                    self.current_case_id = case_id
                    self.current_case_name = case_name
                    case_results = fetch_all_results(case_id)
                    self.display_results(case_results)
                    messagebox.showinfo("Success", 
                    f"Case '{case_name}' created successfully!\n"
                    f"Found {len(case_results)} vulnerabilities.")
                    dialog.destroy()
                else:
                    messagebox.showinfo("Info", "No vulnerabilities found in the scan")
                    dialog.destroy()
               
            except sqlite3.IntegrityError:
                messagebox.showerror("Error", "A case with this name already exists")
            except Exception as e:
                messagebox.showerror("Error", f"Failed to create case: {str(e)}")
        ttk.Button(dialog, text="Create", command=submit).pack(pady=10)

    def clear_display(self):
        """Clear the treeview display"""
        for item in self.tree.get_children():
            self.tree.delete(item)

    def load_case(self):
        dialog = tk.Toplevel(self.root)
        dialog.title("Load Case")
        dialog.geometry("300x400")
    
        ttk.Label(dialog, text="Select a case to load:").pack(pady=5)
    
        frame = ttk.Frame(dialog)
        frame.pack(fill="both", expand=True, padx=5)
    
        scrollbar = ttk.Scrollbar(frame)
        scrollbar.pack(side="right", fill="y")
    
        listbox = tk.Listbox(frame, yscrollcommand=scrollbar.set)
        listbox.pack(side="left", fill="both", expand=True)
    
        scrollbar.config(command=listbox.yview)
    
    # Get all cases and populate listbox
        conn = sqlite3.connect(DB_NAME)
        cursor = conn.cursor()
        cursor.execute("SELECT id, case_name FROM cases ORDER BY created_at DESC")
        cases = cursor.fetchall()
        conn.close()
    
    # Store case IDs for reference
        case_ids = {case[1]: case[0] for case in cases}
    
        for case_id, case_name in cases:
            listbox.insert(tk.END, case_name)
    
        def load_selected():
            if not listbox.curselection():
                messagebox.showerror("Error", "Please select a case")
                return
        
            case_name = listbox.get(listbox.curselection())
            case_id = case_ids[case_name]
    
            try:
            # Clear existing display
                self.clear_display()
        
        # Fetch results only for this case
                results = fetch_all_results(case_id)
        
                if results:
            # Store current case information
                    self.current_case_id = case_id
                    self.current_case_name = case_name
            
                    self.display_results(results)
                    dialog.destroy()
                    messagebox.showinfo("Success", 
                        f"Case '{case_name}' loaded successfully!\n"
                        f"Showing {len(results)} vulnerabilities.")
                else:
                    messagebox.showinfo("Info", "No results found for this case")
            except Exception as e:
                messagebox.showerror("Error", f"Failed to load case: {str(e)}")
        ttk.Button(dialog, text="Load", command=load_selected).pack(pady=10)

    def delete_case(self):
        dialog = tk.Toplevel(self.root)
        dialog.title("Delete Case")
        dialog.geometry("300x400")
    
        ttk.Label(dialog, text="Select a case to delete:").pack(pady=5)
    
    # Create listbox with scrollbar
        frame = ttk.Frame(dialog)
        frame.pack(fill="both", expand=True, padx=5)
    
        scrollbar = ttk.Scrollbar(frame)
        scrollbar.pack(side="right", fill="y")
    
        listbox = tk.Listbox(frame, yscrollcommand=scrollbar.set)
        listbox.pack(side="left", fill="both", expand=True)
    
        scrollbar.config(command=listbox.yview)
    
    # Get all cases and populate listbox
        conn = sqlite3.connect(DB_NAME)
        cursor = conn.cursor()
        cursor.execute("""
            SELECT c.case_name, COUNT(sr.id) as vuln_count 
            FROM cases c 
            LEFT JOIN scan_results sr ON c.id = sr.case_id 
            GROUP BY c.case_name
    """)
        cases = cursor.fetchall()
        conn.close()
    
        for case, count in cases:
            listbox.insert(tk.END, f"{case} ({count} vulnerabilities)")
    
        def delete_selected():
            if not listbox.curselection():
                messagebox.showerror("Error", "Please select a case")
                return
            
            case_name = listbox.get(listbox.curselection()).split(" (")[0]
            if messagebox.askyesno("Confirm", f"Are you sure you want to delete case '{case_name}'?"):
                try:
                    conn = sqlite3.connect(DB_NAME)
                    cursor = conn.cursor()
                    cursor.execute("DELETE FROM cases WHERE case_name = ?", (case_name,))
                    conn.commit()
                    conn.close()
                    listbox.delete(listbox.curselection())
                    messagebox.showinfo("Success", f"Case '{case_name}' deleted successfully!")
                except Exception as e:
                    messagebox.showerror("Error", f"Failed to delete case: {str(e)}")
    
        ttk.Button(dialog, text="Delete", command=delete_selected).pack(pady=10)

    def show_cases_summary(self):
        dialog = tk.Toplevel(self.root)
        dialog.title("Cases Summary")
        dialog.geometry("500x400")
    
    # Create tree view
        tree = ttk.Treeview(dialog, columns=("Case", "Vulnerabilities", "Date"), show="headings")
        tree.heading("Case", text="Case Name")
        tree.heading("Vulnerabilities", text="Total Vulnerabilities")
        tree.heading("Date", text="Created At")
        tree.pack(fill="both", expand=True, padx=5, pady=5)
    
    # Add scrollbar
        scrollbar = ttk.Scrollbar(dialog, orient="vertical", command=tree.yview)
        scrollbar.pack(side="right", fill="y")
        tree.configure(yscrollcommand=scrollbar.set)
    
    # Populate tree
        conn = sqlite3.connect(DB_NAME)
        cursor = conn.cursor()
        cursor.execute("""
            SELECT c.case_name, COUNT(sr.id) as vuln_count, c.created_at
            FROM cases c 
            LEFT JOIN scan_results sr ON c.id = sr.case_id 
            GROUP BY c.case_name, c.created_at
        """)
        cases = cursor.fetchall()
        conn.close()
    
        for case in cases:
            tree.insert("", "end", values=case)
    def clear_database_prompt(self):
        """Prompt user for database clearing confirmation."""
        if messagebox.askyesno("Confirm Clear", 
                          "Are you sure you want to clear the entire database?\n"
                          "This action cannot be undone!",
                          icon='warning'):
            if clear_database():
                self.clear_display()
            # Reset current case tracking
                self.current_case_id = None
                self.current_case_name = None
                messagebox.showinfo("Success", "Database cleared successfully")
            else:
                messagebox.showerror("Error", "Failed to clear database")

    def export_database_prompt(self):
        """Prompt user for database export location."""
        export_path = filedialog.asksaveasfilename(
            defaultextension=".db",
            filetypes=[("SQLite Database", "*.db")],
            title="Export Database"
        )
    
        if export_path:
            if export_database(export_path):
                messagebox.showinfo("Success", f"Database exported successfully to:\n{export_path}")
            else:
                messagebox.showerror("Error", "Failed to export database")

    def import_database_prompt(self):
        """Prompt user for database import file."""
        import_path = filedialog.askopenfilename(
            filetypes=[("SQLite Database", "*.db")],
            title="Import Database"
        )
    
        if import_path:
            if messagebox.askyesno("Confirm Import", 
                              "Importing will replace your current database.\n"
                              "Are you sure you want to continue?",
                              icon='warning'):
                if import_database(import_path):
                    self.clear_display()
                # Reset current case tracking
                    self.current_case_id = None
                    self.current_case_name = None
                    messagebox.showinfo("Success", "Database imported successfully")
                else:
                    messagebox.showerror("Error", "Failed to import database")
    def show_statistics(self):
        """Shows statistical visualization of the scan results."""
        try:
            import matplotlib.pyplot as plt
            from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg
            import numpy as np

            if self.current_case_id:
                results = fetch_all_results(self.current_case_id)
                title_suffix = f" for case: {self.current_case_name}"
            else:
                results = fetch_all_results()
                title_suffix = " for all cases"

            if not results:
                messagebox.showinfo("Info", "No data available for visualization")
                return

        # Create statistics window
            dialog = tk.Toplevel(self.root)
            dialog.title("Statistics Visualization" + title_suffix)
            dialog.geometry("1000x800")

        # Create notebook for tabs
            notebook = ttk.Notebook(dialog)
            notebook.pack(fill='both', expand=True, padx=5, pady=5)

        # Process data
            vuln_types = {}
            severity_levels = {'High': 0, 'Medium': 0, 'Low': 0}
        
            for result in results:
            # Count vulnerability types
                vuln = result.get('vulnerability', 'Unknown')
                vuln_types[vuln] = vuln_types.get(vuln, 0) + 1
            
            # Count severity levels
                level = result.get('risk_level', 'Unknown')
                if level in severity_levels:
                    severity_levels[level] += 1

        # Create vulnerability types bar chart
            fig1, ax1 = plt.subplots(figsize=(10, 6))
            vulnerabilities = list(vuln_types.keys())
            counts = list(vuln_types.values())
        
            bars = ax1.bar(vulnerabilities, counts)
            ax1.set_title('Vulnerabilities by Type')
            ax1.set_xlabel('Vulnerability Type')
            ax1.set_ylabel('Count')
            plt.xticks(rotation=45, ha='right')
        
        # Add value labels on top of bars
            for bar in bars:
                height = bar.get_height()
                ax1.text(bar.get_x() + bar.get_width()/2., height,
                        f'{int(height)}',
                        ha='center', va='bottom')

        # Create canvas for bar chart
            bar_frame = ttk.Frame(notebook)
            canvas1 = FigureCanvasTkAgg(fig1, bar_frame)
            canvas1.draw()
            canvas1.get_tk_widget().pack(fill=tk.BOTH, expand=True)
            notebook.add(bar_frame, text='Vulnerabilities by Type')

        # Create severity levels pie chart
            fig2, ax2 = plt.subplots(figsize=(8, 8))
            labels = list(severity_levels.keys())
            sizes = list(severity_levels.values())
            colors = ['#ff9999', '#66b3ff', '#99ff99']
        
            ax2.pie(sizes, labels=labels, colors=colors, autopct='%1.1f%%',
                startangle=90)
            ax2.axis('equal')
            ax2.set_title('Distribution by Risk Level')

        # Create canvas for pie chart
            pie_frame = ttk.Frame(notebook)
            canvas2 = FigureCanvasTkAgg(fig2, pie_frame)
            canvas2.draw()
            canvas2.get_tk_widget().pack(fill=tk.BOTH, expand=True)
            notebook.add(pie_frame, text='Risk Level Distribution')

        # Add summary frame
            summary_frame = ttk.Frame(notebook)
            summary_frame.pack(fill='both', expand=True)
        
        # Add summary statistics
            total_files = len(set(result['file_path'] for result in results))
            total_vulns = len(results)
        
            ttk.Label(summary_frame, 
                 text=f"Total Files Scanned: {total_files}",
                 font=('Arial', 12, 'bold')).pack(pady=10)
            ttk.Label(summary_frame, 
                 text=f"Total Vulnerabilities: {total_vulns}",
                 font=('Arial', 12, 'bold')).pack(pady=10)
        
        # Add details for each severity level
            for level, count in severity_levels.items():
                ttk.Label(summary_frame, 
                    text=f"{level} Risk Vulnerabilities: {count}",
                    font=('Arial', 11)).pack(pady=5)

            notebook.add(summary_frame, text='Summary')
        except Exception as e:
            messagebox.showerror("Error", f"Failed to display statistics: {str(e)}")
        
if __name__ == "__main__":
    root = tk.Tk()
    app = CryptoInventoryTool(root)
    root.mainloop()


