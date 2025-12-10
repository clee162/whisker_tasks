## Author: Ziyue Liu. Date: 27/07/2023;
## This code is to upload the sketch to the arduino and record and write the
## arduino output into a text file.

## This code requires arduino-cli. Please ensure the arduino-cli file is in the
## directory folder.

## To use this code, please run the main code which are behaviour_run or behaviour_stop.

import serial
import time
import subprocess
import os
import shutil

class UploadAndWrite:    
    # This function is to set up the basic parameters of arduino and sketch path.
    def __init__(self, port="", fqbn="arduino:avr:uno", sketch="", stop_sketch="", save_folder_path="", temp_path=""):
        # Set up the arduino parameters and sketch
        self.port = port # The port using
        self.fqbn = fqbn  # Full qualified board name for the board using
        # The sketch pathway
        self.sketch = sketch
        # The pathway of sketch for initialization and termination of arduino.
        self.stop_sketch = stop_sketch
        # Set up the folder path to the saving file
        self.save_folder_path = save_folder_path
        # Set up the location where compiled temp sketch will be saved
        self.temp_path = temp_path
   
    
   # This function is to create or open mouse folder and return a path to savefile.
    def create_data_folder(self):
        mouse_id = input("Enter the Mouse ID: ")
        date = input("Enter the date: ")
        file_name = mouse_id + "_" + date + ".txt"
        index = 1
        
        # Setting up the saving file pathway
        mouse_folder_path = os.path.join(self.save_folder_path, mouse_id)
        if not os.path.exists(mouse_folder_path):
            os.makedirs(mouse_folder_path)
        
        save_file_path = os.path.join(mouse_folder_path, file_name)
        while os.path.exists(save_file_path):
            file_name = mouse_id + "_" + date + f"({index}).txt"
            save_file_path = os.path.join(mouse_folder_path, file_name)
            index = index + 1
        return save_file_path
        
        
    # This function is to compile the sketches.    
    def compile_sketch(self, sketch):
        # Delete old temp directory if it exists
        if os.path.exists(self.temp_path):
            shutil.rmtree(self.temp_path)
        # Create new temp directory
        os.makedirs(self.temp_path)
        
        # Set up a cmd list for compile using arduino-cli
        cmd = ['arduino-cli', 'compile', '--output-dir', self.temp_path , '-b', self.port, '-b', self.fqbn, sketch]
        # Setup the parameters of input and output of arduino process
        process = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        # Start the subprocess and return the process output and errors
        stdout, stderr = process.communicate()
        # For errors
        if process.returncode != 0:
            print(f"Error: {stderr.decode()}")
        else:
            print(f"Output: {stdout.decode()}")
        
        
    # This function is to upload the sketch to the arduino.
    def upload_sketch(self, sketch):
        cmd = ['arduino-cli', 'upload', '--input-dir', self.temp_path ,'-p', self.port, '-b', self.fqbn, sketch] # Generatea commend list
        # Setup the parameters of input and output of arduino process
        process = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
        # Start the subprocess and return the process output and errors
        stdout, stderr = process.communicate()
        # For errors
        if process.returncode != 0:
            print(f"Error: {stderr.decode()}")
        else:
            print(f"Output: {stdout.decode()}") 
     
    # This function is to stop the initial movements of arduino setup when it is just connected.
    def stop(self):
        self.compile_sketch(self.stop_sketch) # Compile the stop sketch.
        self.upload_sketch(self.stop_sketch) # Upload the stop sketch to initialize and stop aruduino running.
    
    # This is the main function of this script. This function will run the arduino,
    # and record its output and write them into save_file.
    # If the output was not successfully writen into text, the serial communication
    # frequency might be the cause, please change that in this function.
    def arduino_run(self):       
        save_file_path = self.create_data_folder() # Generate the file pathway and return to main function.
        save_file = open(save_file_path,'w') # Generate and make the save_file writable.
    
        # Upload the Sketch to run the arduino
        self.compile_sketch(self.sketch)
        self.upload_sketch(self.sketch)
    
        ## Saving the output text in save_file
        try:
            arduino = serial.Serial(self.port, 115200)
            time.sleep(2)  # wait for arduino preparation
    
            while True:  # An infinite loop
                while arduino.in_waiting:  # if there is data waiting to be read
                    line = arduino.readline().decode('utf-8')#.strip()# read a line and decode it from bytes to char
                    print(line, flush=True)
                    save_file.write(line) # write the line into the saving file
                    save_file.flush() # ensure that all files were wrote into the file
        # To give the code a way to terminate from infinate loop
        except KeyboardInterrupt:
            print("Interrupted by user")
        except Exception as e:
            print("Error: ", e)
        # To send a b signal to the arduino to start the termination process in the
        # sketch and close the serial communication.
        finally:
            if 'arduino' in locals():
                arduino.write(b'b')
                arduino.close()
            if 'save_file' in locals():
                save_file.close()

        

    

    
    
    