


import tkinter as tk



from tkinter import messagebox
import requests
import json
import threading
import time
import webbrowser
import subprocess

# Firebase credentials
firebase_host = "https://waage-46348-default-rtdb.firebaseio.com/"
sensor_url = f"{firebase_host}/sensor.json"
reset_url = f"{firebase_host}/reset.json"
unit_url = f"{firebase_host}/unit.json"

class SensorDataApp:
    def __init__(self, root):
        self.root = root
        self.root.title("Sensor Data Monitor")

        self.temperature = None
        self.humidity = None
        self.gewicht = None
        self.selected_unit = "ml Milch"

        # To store last sensor data and timestamp
        self.last_data = {}
        self.last_update_time = time.time()

        # Set up the UI
        self.setup_ui()

        # Start periodic data fetching and connection checking
        self.start_periodic_fetch()
        self.start_connection_check()

    def setup_ui(self):
        self.temperature_label = tk.Label(self.root, text="Temperature: Loading...", font=("Arial", 16))
        self.temperature_label.pack(pady=10)

        self.humidity_label = tk.Label(self.root, text="Humidity: Loading...", font=("Arial", 16))
        self.humidity_label.pack(pady=10)

        self.gewicht_label = tk.Label(self.root, text="Weight: Loading...", font=("Arial", 16))
        self.gewicht_label.pack(pady=10)

        self.reset_button = tk.Button(self.root, text="Reset Weight", command=self.reset_gewicht, bg="purple", fg="white", font=("Arial", 16))
        self.reset_button.pack(pady=20)

        self.unit_label = tk.Label(self.root, text="Select Unit", font=("Arial", 16))
        self.unit_label.pack(pady=10)

        self.unit_var = tk.StringVar(value=self.selected_unit)
        self.unit_dropdown = tk.OptionMenu(self.root, self.unit_var, "ml Milch", "ml Wasser", "g", command=self.change_unit)
        self.unit_dropdown.pack(pady=10)

        self.connect_button = tk.Button(self.root, text="Connect to ESP32 AP", command=self.open_config_page, bg="blue", fg="white", font=("Arial", 16))
        self.connect_button.pack(pady=20)

        # Create a canvas for status indicator
        self.canvas = tk.Canvas(self.root, width=50, height=50)
        self.canvas.pack(pady=10)

        # Draw the initial status indicator
        self.status_indicator = self.canvas.create_oval(10, 10, 40, 40, fill="gray", outline="black")

    def start_periodic_fetch(self):
        def fetch_data():
            while True:
                self.fetch_sensor_data()
                time.sleep(0.2)  # Fetch data every 200ms

        thread = threading.Thread(target=fetch_data, daemon=True)
        thread.start()

    def start_connection_check(self):
        def check_connection():
            while True:
                self.check_esp32_connection()
                time.sleep(5)  # Check connection every 5 seconds

        thread = threading.Thread(target=check_connection, daemon=True)
        thread.start()

    def fetch_sensor_data(self):
        try:
            response = requests.get(sensor_url)
            if response.status_code == 200:
                data = response.json()
                new_data = {
                    'temperature': data.get('temperature'),
                    'humidity': data.get('humidity'),
                    'gewicht': data.get('gewicht')
                }

                # Update UI if data has changed
                if new_data != self.last_data:
                    self.last_data = new_data
                    self.last_update_time = time.time()
                    self.temperature = new_data['temperature']
                    self.humidity = new_data['humidity']
                    self.gewicht = new_data['gewicht']
                    self.update_ui()
                    self.update_status_indicator("green")
                elif time.time() - self.last_update_time >= 10:
                    self.update_status_indicator("red")
            else:
                print("Failed to load sensor data")
        except Exception as e:
            print(f"Error: {e}")

    def update_ui(self):
        if self.temperature is not None:
            self.temperature_label.config(text=f"Temperature: {self.temperature:.2f} °C")
        if self.humidity is not None:
            self.humidity_label.config(text=f"Humidity: {self.humidity:.2f} %")
        if self.gewicht is not None:
            unit = 'ml' if 'ml' in self.selected_unit else 'g'
            self.gewicht_label.config(text=f"Weight: {self.gewicht:.2f} {unit}")

    def reset_gewicht(self):
        try:
            response = requests.put(reset_url, headers={"Content-Type": "application/json"}, data=json.dumps({"offset": True}))
            if response.status_code == 200:
                messagebox.showinfo("Success", "Weight reset successfully.")
            else:
                messagebox.showerror("Error", "Failed to reset weight.")
        except Exception as e:
            messagebox.showerror("Error", f"Error: {e}")

    def change_unit(self, selected_unit):
        self.selected_unit = selected_unit
        try:
            response = requests.put(unit_url, headers={"Content-Type": "application/json"}, data=json.dumps({"selectedUnit": selected_unit}))
            if response.status_code == 200:
                print("Unit updated successfully.")
            else:
                print("Failed to update unit.")
        except Exception as e:
            print(f"Error: {e}")

    def open_config_page(self):
        config_url = "http://192.168.4.1/"
        webbrowser.open(config_url)

    def check_esp32_connection(self):
        try:
            # Check Wi-Fi connection
            result = subprocess.run(['netsh', 'wlan', 'show', 'interfaces'], capture_output=True, text=True)
            if "ESP32_Config" in result.stdout:
                self.update_status_indicator("yellow")
            else:
                response = requests.get("http://192.168.4.1/")
                if response.status_code == 200:
                    self.update_status_indicator("green")
                else:
                    self.update_status_indicator("red")
        except requests.RequestException:
            self.update_status_indicator("red")

    def update_status_indicator(self, color):
        self.canvas.itemconfig(self.status_indicator, fill=color)

def main():
    root = tk.Tk()
    app = SensorDataApp(root)
    root.mainloop()

if __name__ == "__main__":
    main()
 
