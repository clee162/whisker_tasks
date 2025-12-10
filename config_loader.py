"""
Configuration loader for behavioral control system.
Reads settings from config.json file.

Author: Candice Lee
Date: 2025-12-09
"""

import json
import os
import sys

def load_config(config_path="config.json"):
    """
    Load configuration from JSON file.
    
    Args:
        config_path: Path to config.json file (default: "config.json")
        
    Returns:
        dict: Configuration dictionary
        
    Raises:
        FileNotFoundError: If config.json doesn't exist
        json.JSONDecodeError: If config.json is invalid
    """
    if not os.path.exists(config_path):
        print(f"ERROR: Configuration file '{config_path}' not found!")
        print("Please copy 'config.example.json' to 'config.json' and configure it for your system.")
        sys.exit(1)
    
    try:
        with open(config_path, 'r') as f:
            config = json.load(f)
        return config
    except json.JSONDecodeError as e:
        print(f"ERROR: Invalid JSON in configuration file: {e}")
        sys.exit(1)

def get_arduino_config(config):
    """Extract Arduino configuration from config dict."""
    return config.get('arduino', {})

def get_paths_config(config):
    """Extract paths configuration from config dict."""
    return config.get('paths', {})

