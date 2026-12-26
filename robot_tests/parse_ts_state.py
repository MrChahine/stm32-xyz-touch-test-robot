import sys

def parse_data(raw_bytes, size):
    """
    Parse bytes into integer value based on size
    """
    if not raw_bytes or len(raw_bytes) < size:
        return 0

    try:
        if size == 12:
            # TS_State structure: 3 x uint32_t (4 bytes each)
            touch_detected = int.from_bytes(raw_bytes[0:4], 'little')
            x = int.from_bytes(raw_bytes[4:8], 'little')
            y = int.from_bytes(raw_bytes[8:12], 'little')
            return [touch_detected, x, y]
        else:
            # Single value (for x and y coordinates)
            return [int.from_bytes(raw_bytes[0:size], 'little')]
    except Exception as e:
        print(f"Error parsing data: {e}", file=sys.stderr)
        return [0]

if __name__ == "__main__":
    if len(sys.argv) != 3:
        print("Usage: python parse_ts_state.py <input_file> <size>", file=sys.stderr)
        sys.exit(1)
    
    input_file = sys.argv[1]
    size = int(sys.argv[2])
    
    try:
        with open(input_file, 'rb') as f:
            raw_bytes = f.read(size)
        
        parsed = parse_data(raw_bytes, size)
        
        # Print results on separate lines
        for value in parsed:
            print(value)
        
    except Exception as e:
        print(f"Error reading file: {e}", file=sys.stderr)
        # Return zeros based on expected size
        if size == 12:
            print("0\n0\n0")
        else:
            print("0")
        sys.exit(1)