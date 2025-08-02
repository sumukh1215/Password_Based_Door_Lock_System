import cv2
import mediapipe as mp
import serial
import time
import face_recognition
import numpy as np

import os
from datetime import datetime
import requests
import matplotlib.pyplot as plt
import pandas as pd

API_KEY = "OILS29R8HNRFA8R4"
BASE_URL = "https://api.thingspeak.com/update"

def load_known_faces():
    known_face_encodings = []
    known_face_names = []
    
    # Create a folder named 'authorized_faces' and put your photos there
    faces_dir = 'authorized_faces'
    
    if not os.path.exists(faces_dir):
        os.makedirs(faces_dir)
        print(f"Please add authorized face images to the '{faces_dir}' folder")
        return [], []
        
    for filename in os.listdir(faces_dir):
        if filename.endswith((".jpg", ".jpeg", ".png")):
            image_path = os.path.join(faces_dir, filename)
            face_image = face_recognition.load_image_file(image_path)
            face_encoding = face_recognition.face_encodings(face_image)
            
            if len(face_encoding) > 0:
                known_face_encodings.append(face_encoding[0])
                known_face_names.append(filename.split('.')[0])
    
    return known_face_encodings, known_face_names

def initialize_serial():
    try:
        ser = serial.Serial('COM11', 9600, timeout=1)
        time.sleep(2)
        print("Successfully connected to Arduino on COM11")
        return ser
    except:
        print("Error: Could not connect to Arduino")
        return None

def log_access_for_graph(name, timestamp):
    try:
        # Convert name to numeric value for graphing
        # Each unique name gets a different number
        name_to_number = {
            "Keypad_User": 1,
            "Unknown": 0
            # Add face recognition names here with different numbers
            # "John": 2,
            # "Alice": 3,
            # etc.
        }
        
        numeric_value = name_to_number.get(name, 4)  # 4 for any new names
        
        payload = {
            'api_key': API_KEY,
            'field1': numeric_value,    # Numeric value for name (for graphing)
            'field2': name,             # Actual name (for reference)
            'field3': timestamp         # Timestamp
        }
        
        response = requests.get(BASE_URL, params=payload)
        
        if response.status_code == 200:
            print(f"Logged access: {name} at {timestamp}")
        else:
            print(f"Failed to log data. Status code: {response.status_code}")
            
        # ThingSpeak rate limit
        time.sleep(15)
            
    except Exception as e:
        print(f"Error logging access: {str(e)}")

def detect_faces():
    # Load authorized faces
    print("Loading authorized faces...")
    known_face_encodings, known_face_names = load_known_faces()
    
    if not known_face_encodings:
        print("No authorized faces found! Please add images to the 'authorized_faces' folder")
        return

    print(f"Loaded {len(known_face_encodings)} authorized faces")

    cap = cv2.VideoCapture(0)
    ser = initialize_serial()
    
    face_detected_time = 0
    door_unlocked = False
    
    # For better performance
    process_this_frame = True
    
    while cap.isOpened():
        if ser and ser.in_waiting:
            message = ser.readline().decode('utf-8').strip()
            if message.startswith('P'):
                status, timestamp, user = message.split(',')
                if status == 'P1':
                    log_access_for_graph(user, timestamp)
        
        success, frame = cap.read()
        if not success:
            print("Failed to capture frame")
            continue

        # Only process every other frame to save time
        if process_this_frame:
            # Resize frame for faster face recognition
            small_frame = cv2.resize(frame, (0, 0), fx=0.25, fy=0.25)
            
            # Convert from BGR to RGB
            rgb_frame = cv2.cvtColor(small_frame, cv2.COLOR_BGR2RGB)

            # Find all faces in the current frame
            face_locations = face_recognition.face_locations(rgb_frame)
            face_encodings = face_recognition.face_encodings(rgb_frame, face_locations)

            face_names = []
            authorized = False

            for face_encoding in face_encodings:
                # Check if the face matches any authorized faces
                matches = face_recognition.compare_faces(known_face_encodings, face_encoding, tolerance=0.6)
                
                if True in matches:
                    authorized = True
                    match_index = matches.index(True)
                    name = known_face_names[match_index]
                    face_names.append(f"Authorized: {name}")
                else:
                    face_names.append("Unauthorized")

            # If authorized face detected
            if authorized and not door_unlocked:
                if face_detected_time == 0:
                    face_detected_time = time.time()
                elif time.time() - face_detected_time >= 2:
                    if ser:
                        ser.write(b'O')
                        print("Authorized face verified - Door unlocked")
                        # Extract just the name without "Authorized: "
                        authorized_name = face_names[0].split(': ')[1]
                        timestamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
                        log_access_for_graph(authorized_name, timestamp)
                    door_unlocked = True
                    face_detected_time = 0
            elif not authorized:
                face_detected_time = 0
                door_unlocked = False

            # Draw results on frame
            for (top, right, bottom, left), name in zip(face_locations, face_names):
                # Scale back up face locations since the frame we detected in was scaled
                top *= 4
                right *= 4
                bottom *= 4
                left *= 4

                # Draw box
                color = (0, 255, 0) if "Authorized" in name else (0, 0, 255)
                cv2.rectangle(frame, (left, top), (right, bottom), color, 2)

                # Draw label
                cv2.rectangle(frame, (left, bottom - 35), (right, bottom), color, cv2.FILLED)
                cv2.putText(frame, name, (left + 6, bottom - 6), 
                          cv2.FONT_HERSHEY_SIMPLEX, 0.6, (255, 255, 255), 1)

        process_this_frame = not process_this_frame

        # Display status
        if face_locations:
            status = "Authorized Face Detected" if authorized else "Unauthorized Face"
            color = (0, 255, 0) if authorized else (0, 0, 255)
        else:
            status = "No Face Detected"
            color = (0, 255, 0)
            
        cv2.putText(frame, status, (10, 30), cv2.FONT_HERSHEY_SIMPLEX, 1, color, 2)

        cv2.imshow('Face Recognition', frame)
        
        if cv2.waitKey(1) & 0xFF == ord('q'):
            break

    cap.release()
    cv2.destroyAllWindows()
    if ser:
        ser.close()

if __name__ == "__main__":
    detect_faces()