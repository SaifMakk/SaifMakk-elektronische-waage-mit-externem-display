import 'package:flutter/material.dart';
import 'package:http/http.dart' as http;
import 'dart:convert';
import 'dart:async';
import 'package:url_launcher/url_launcher.dart';
import 'package:connectivity/connectivity.dart';
import 'package:wifi_info_flutter/wifi_info_flutter.dart';

void main() {
  runApp(MyApp());
}

class MyApp extends StatelessWidget {
  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      title: 'Sensor Data Monitor',
      theme: ThemeData(
        primarySwatch: Colors.blue,
      ),
      home: HomeScreen(),
    );
  }
}

class HomeScreen extends StatefulWidget {
  @override
  _HomeScreenState createState() => _HomeScreenState();
}

class _HomeScreenState extends State<HomeScreen> {
  double? temperature;
  double? humidity;
  double? gewicht;
  String selectedUnit = "ml Milch";
  String apiUrl = "https://waage-46348-default-rtdb.firebaseio.com/sensor.json";
  String resetUrl =
      "https://waage-46348-default-rtdb.firebaseio.com/reset.json";
  String unitUrl = "https://waage-46348-default-rtdb.firebaseio.com/unit.json";
  Timer? _timer;
  Timer? _connectionTimer;
  Color statusColor = Colors.grey;

  @override
  void initState() {
    super.initState();
    _timer = Timer.periodic(Duration(milliseconds: 200), (timer) {
      fetchSensorData();
    });
    _connectionTimer = Timer.periodic(Duration(seconds: 5), (timer) {
      checkESP32Connection();
    });
  }

  @override
  void dispose() {
    _timer?.cancel();
    _connectionTimer?.cancel();
    super.dispose();
  }

  Future<void> fetchSensorData() async {
    try {
      final response = await http.get(Uri.parse(apiUrl));
      if (response.statusCode == 200) {
        final data = json.decode(response.body);
        setState(() {
          temperature = (data['temperature'] as num).toDouble();
          humidity = (data['humidity'] as num).toDouble();
          gewicht = (data['gewicht'] as num).toDouble();
          statusColor = Colors.green;
        });
      } else {
        print("Failed to load sensor data");
      }
    } catch (e) {
      print("Error: $e");
    }
  }

  Future<void> resetGewicht() async {
    try {
      final response = await http.put(
        Uri.parse(resetUrl),
        headers: {"Content-Type": "application/json"},
        body: json.encode({"offset": true}),
      );

      if (response.statusCode == 200) {
        print("Gewicht reset successfully.");
      } else {
        print("Failed to reset gewicht.");
      }
    } catch (e) {
      print("Error: $e");
    }
  }

  Future<void> sendUnitToFirebase() async {
    try {
      final response = await http.put(
        Uri.parse(unitUrl),
        headers: {"Content-Type": "application/json"},
        body: json.encode({"selectedUnit": selectedUnit}),
      );

      if (response.statusCode == 200) {
        print("Unit updated successfully.");
      } else {
        print("Failed to update unit.");
      }
    } catch (e) {
      print("Error: $e");
    }
  }

  Future<void> checkESP32Connection() async {
    try {
      var connectivityResult = await (Connectivity().checkConnectivity());
      if (connectivityResult == ConnectivityResult.wifi) {
        // Check if the connected WiFi is ESP32 AP
        final wifiBSSID = await WifiInfo().getWifiBSSID();
        if (wifiBSSID == "ESP32_Config") {
          setState(() {
            statusColor = Colors.yellow;
          });
          return;
        }
      }

      // If not connected to ESP32 AP, check the connection to the ESP32
      final response = await http.get(Uri.parse("http://192.168.4.1/"));
      if (response.statusCode == 200) {
        setState(() {
          statusColor = Colors.green;
        });
      } else {
        setState(() {
          statusColor = Colors.red;
        });
      }
    } catch (e) {
      setState(() {
        statusColor = Colors.red;
      });
      print("Error: $e");
    }
  }

  Future<void> openConfigPage() async {
    const url = "http://192.168.4.1/";
    if (await canLaunch(url)) {
      await launch(url);
    } else {
      throw "Could not launch $url";
    }
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      appBar: AppBar(
        title: Text(
          'Moderne elektronische Waage',
          style: TextStyle(color: Colors.white),
        ),
        backgroundColor: Colors.purple[500],
      ),
      body: Center(
        child: temperature != null && humidity != null && gewicht != null
            ? SingleChildScrollView(
                padding: const EdgeInsets.all(16.0),
                child: Column(
                  mainAxisAlignment: MainAxisAlignment.center,
                  children: [
                    SensorCard(
                      icon: Icons.thermostat_outlined,
                      label: 'Temperatur',
                      value: '$temperature',
                      unit: '°C',
                      color: Colors.orangeAccent,
                    ),
                    SizedBox(height: 16),
                    SensorCard(
                      icon: Icons.water_damage_outlined,
                      label: 'Feuchtigkeit',
                      value: '$humidity',
                      unit: '%',
                      color: Colors.lightBlueAccent,
                    ),
                    SizedBox(height: 16),
                    SensorCard(
                      icon: Icons.line_weight,
                      label: 'Gewicht',
                      value: '${gewicht!.toStringAsFixed(2)}',
                      unit: selectedUnit.contains('ml') ? 'ml' : 'g',
                      color: Colors.greenAccent,
                    ),
                    SizedBox(height: 32),
                    Row(
                      mainAxisAlignment: MainAxisAlignment.center,
                      children: [
                        ElevatedButton(
                          onPressed: resetGewicht,
                          style: ElevatedButton.styleFrom(
                            backgroundColor: Colors.purple[500],
                            padding: EdgeInsets.symmetric(
                                horizontal: 32, vertical: 16),
                            textStyle: TextStyle(
                                fontSize: 20, fontWeight: FontWeight.bold),
                            shape: RoundedRectangleBorder(
                              borderRadius: BorderRadius.circular(15.0),
                            ),
                          ),
                          child: Text(
                            "Gewicht zurücksetzen",
                            style: TextStyle(
                                fontSize: 18,
                                fontWeight: FontWeight.bold,
                                color: Colors.white),
                          ),
                        ),
                        SizedBox(width: 16),
                        DropdownButton<String>(
                          value: selectedUnit,
                          icon: Icon(Icons.arrow_drop_down),
                          iconSize: 24,
                          elevation: 16,
                          style:
                              TextStyle(color: Colors.deepPurple, fontSize: 18),
                          underline: Container(
                            height: 2,
                            color: Colors.deepPurpleAccent,
                          ),
                          onChanged: (String? newValue) {
                            setState(() {
                              selectedUnit = newValue!;
                              sendUnitToFirebase();
                            });
                          },
                          items: <String>['ml Milch', 'ml Wasser', 'g']
                              .map<DropdownMenuItem<String>>((String value) {
                            return DropdownMenuItem<String>(
                              value: value,
                              child: Text(value),
                            );
                          }).toList(),
                        ),
                      ],
                    ),
                    SizedBox(height: 32),
                    ElevatedButton(
                      onPressed: openConfigPage,
                      style: ElevatedButton.styleFrom(
                        backgroundColor: Colors.blue,
                        padding:
                            EdgeInsets.symmetric(horizontal: 32, vertical: 16),
                        textStyle: TextStyle(
                            fontSize: 20, fontWeight: FontWeight.bold),
                        shape: RoundedRectangleBorder(
                          borderRadius: BorderRadius.circular(15.0),
                        ),
                      ),
                      child: Text(
                        "Mit ESP32 AP verbinden",
                        style: TextStyle(
                            fontSize: 18,
                            fontWeight: FontWeight.bold,
                            color: Colors.white),
                      ),
                    ),
                    SizedBox(height: 16),
                    Container(
                      width: 50,
                      height: 50,
                      decoration: BoxDecoration(
                        color: statusColor,
                        shape: BoxShape.circle,
                      ),
                    ),
                  ],
                ),
              )
            : CircularProgressIndicator(),
      ),
    );
  }
}

class SensorCard extends StatelessWidget {
  final IconData icon;
  final String label;
  final String value;
  final String unit;
  final Color color;

  const SensorCard({
    required this.icon,
    required this.label,
    required this.value,
    required this.unit,
    required this.color,
  });

  @override
  Widget build(BuildContext context) {
    return Card(
      shape: RoundedRectangleBorder(
        borderRadius: BorderRadius.circular(15.0),
      ),
      elevation: 10,
      child: Padding(
        padding: const EdgeInsets.all(8.0),
        child: ListTile(
          leading: Icon(icon, size: 50, color: color),
          title: Text(
            label,
            style: TextStyle(
              fontSize: 24,
              fontWeight: FontWeight.bold,
              color: Colors.grey[800],
            ),
          ),
          trailing: Text(
            '$value $unit',
            style: TextStyle(
              fontSize: 25,
            ),
          ),
        ),
      ),
    );
  }
}
