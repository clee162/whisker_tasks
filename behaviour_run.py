"""
Python wrapper for running arduino behavior set up.

Author: Candice Lee and Ziyue Liu
Date: 2025-12-09
"""

import os
import config_loader
import upload_and_write as UW

def behaviour_run():
    """Run behavioral experiment (sketch chosen in config.json)."""
    # Load configuration
    config = config_loader.load_config()
    arduino_config = config_loader.get_arduino_config(config)
    paths_config = config_loader.get_paths_config(config)
    
    # Get Arduino settings
    port = arduino_config.get('port', 'COM17')
    fqbn = arduino_config.get('fqbn', 'arduino:avr:uno')
    
    # Get which sketch to run from config
    current_sketch_name = arduino_config.get('current_sketch', 'pavlovian_texture')
    sketches = arduino_config.get('sketches', {})
    
    # Get sketch paths (use relative paths from config)
    script_dir = os.path.dirname(os.path.abspath(__file__))
    sketch_rel = sketches.get(current_sketch_name, 'Arduino/PavlovianTexture/PavlovianTexture.ino')
    stop_sketch_rel = sketches.get('initialize_and_end', 'Arduino/initialize_and_end/initialize_and_end.ino')
    
    sketch = os.path.join(script_dir, sketch_rel)
    stop_sketch = os.path.join(script_dir, stop_sketch_rel)
    
    print(f"Running experiment: {current_sketch_name}")
    print(f"Sketch: {sketch}")
    
    # Get save paths
    save_folder_path = paths_config.get('data_save_folder', './behaviour_data')
    temp_path = paths_config.get('temp_compilation_folder', './temp_arduino')
    
    # Initialize and run experiment
    uw = UW.UploadAndWrite(port, fqbn, sketch, stop_sketch, save_folder_path, temp_path)
    uw.arduino_run()

if __name__ == "__main__":
    behaviour_run()

