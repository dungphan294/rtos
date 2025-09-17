# Linux Kernel Device Drivers Project

This project demonstrates the implementation of three different Linux kernel character device drivers that interact with GPIO pins on embedded systems. The drivers include a buzzer controller, a seven-segment display controller, and a basic read/write character device.

## Project Overview

The project consists of three main kernel modules:

1. **Buzzer Driver** - Controls a GPIO-connected buzzer with tone generation
2. **Seven Segment Display Driver** - Controls a 7-segment display via GPIO pins
3. **Hello Device Driver** - A basic character device for read/write operations

## Architecture

```
┌─────────────────┐    ┌─────────────────┐    ┌─────────────────┐
│   Buzzer Driver │    │  7-Segment      │    │  Hello Device   │
│   (/dev/buzzer) │    │  (/dev/seven_   │    │  (/dev/hello_   │
│                 │    │   segment)      │    │   dev)          │
└─────────────────┘    └─────────────────┘    └─────────────────┘
         │                       │                       │
         │                       │                       │
         ▼                       ▼                       ▼
┌─────────────────┐    ┌─────────────────┐    ┌─────────────────┐
│   GPIO Pin 25   │    │  GPIO Pins      │    │   Memory Buffer │
│   (PWM Output)  │    │  0,1,2,3,5,6,7,8│    │   (100 bytes)   │
└─────────────────┘    └─────────────────┘    └─────────────────┘
```

## Module Details

### 1. Buzzer Driver (`buzzer.c` / `buzzer.h`)

**Description**: Controls a buzzer connected to GPIO pin 25 using software PWM to generate musical tones.

**Features**:
- Basic ON/OFF control
- Musical tone generation with specified frequencies
- Pre-programmed musical scale playback
- Software PWM implementation

**Device File**: `/dev/buzzer`

**Usage**:
```bash
# Turn buzzer ON
echo "1" > /dev/buzzer

# Turn buzzer OFF  
echo "0" > /dev/buzzer

# Play musical scale
echo "s" > /dev/buzzer
```

**GPIO Configuration**:
- GPIO Pin: 25 (with offset 512)
- Direction: Output
- Initial State: LOW (0)

**Key Functions**:
- `play_tone(int freq_hz, int duration_ms)` - Generate tone at specific frequency
- `play_scale(void)` - Play C major scale (C6 to C7 and back)
- `buzzer_write()` - Handle write operations from user space

### 2. Seven Segment Display Driver (`seven_segment.c` / `seven_segment.h`)

**Description**: Controls a 7-segment display connected to 8 GPIO pins to display digits 0-9.

**Features**:
- Display digits 0-9
- Common cathode configuration
- Individual segment control (a,b,c,d,e,f,g,dp)

**Device File**: `/dev/seven_segment`

**Usage**:
```bash
# Display digit 5
echo "5" > /dev/seven_segment

# Display digit 0
echo "0" > /dev/seven_segment
```

**GPIO Configuration**:
- GPIO Pins: 0,1,2,3,5,6,7,8 (with offset 512)
- Segments: a,b,c,d,e,f,g,dp respectively
- Direction: Output
- Logic: 0 = segment ON, 1 = segment OFF (common cathode)

**Segment Mapping**:
```
 ┌─a─┐
f│   │b
 ├─g─┤
e│   │c
 └─d─┘ •dp
```

**Key Functions**:
- `show_digit(int num)` - Display specific digit on 7-segment display
- `dev_write()` - Handle write operations from user space

### 3. Hello Device Driver (`hello_dev.c` / `hello_dev.h`)

**Description**: A basic character device driver that provides read/write/seek operations on a kernel buffer.

**Features**:
- Read/Write operations
- File positioning (lseek support)
- 100-byte internal buffer
- Complete file operations implementation

**Device File**: `/dev/hello_dev`

**Usage**:
```bash
# Write to device
echo "Hello World" > /dev/hello_dev

# Read from device
cat /dev/hello_dev

# Using with applications
./test_dev
```

**Key Functions**:
- `my_read()` - Read data from device buffer
- `my_write()` - Write data to device buffer  
- `my_llseek()` - Seek within device buffer

## Test Applications

### 1. Individual Test Programs

#### `test_dev.c`
Tests the hello device driver with basic read/write operations.

```bash
gcc test_dev.c -o test_dev
./test_dev
```

#### `test_seven_seg.c`
Tests the seven segment display by showing digits 0-9 sequentially.

```bash
gcc test_seven_seg.c -o test_seven_seg
./test_seven_seg
```

### 2. Combined Test Applications

#### `test_combine.c`
Tests both seven segment and hello device drivers together, extracting digits from text and displaying them.

```bash
gcc test_combine.c -o test_combine
./test_combine
```

#### `test_all.c`
Comprehensive test application with interactive menu for testing all three drivers.

```bash
gcc test_all.c -o test_all
./test_all
```

**Features**:
- Interactive menu system
- Individual driver testing
- Combined functionality demonstration
- Error handling and user feedback

## Build Instructions

### Building Kernel Modules

```bash
# Ensure kernel headers are installed
sudo apt-get install linux-headers-$(uname -r)

# Build all modules
make

# Load modules
sudo insmod hello_dev.ko
sudo insmod seven_segment.ko  
sudo insmod buzzer.ko

# Check if modules are loaded
lsmod | grep -E "(hello_dev|seven_segment|buzzer)"

# Check device files
ls -l /dev/hello_dev /dev/seven_segment /dev/buzzer
```

### Building Test Applications

```bash
# Build individual test programs
gcc test_dev.c -o test_dev
gcc test_seven_seg.c -o test_seven_seg
gcc test_combine.c -o test_combine
gcc test_all.c -o test_all

# Make executable
chmod +x test_*
```

## Hardware Requirements

### GPIO Pin Assignments

| Component | GPIO Pins | Purpose |
|-----------|-----------|---------|
| Buzzer | 25 | PWM output for tone generation |
| 7-Segment Display | 0,1,2,3,5,6,7,8 | Segment control (a,b,c,d,e,f,g,dp) |

### Circuit Connections

#### Buzzer Circuit
```
GPIO 25 ── Buzzer ── GND
```

#### 7-Segment Display Circuit (Common Anode)
```
GPIO 0 ──── Segment A
GPIO 1 ──── Segment B
GPIO 2 ──── Segment C
GPIO 3 ──── Segment D
GPIO 5 ──── Segment E
GPIO 6 ──── Segment F  
GPIO 7 ──── Segment G
GPIO 8 ──── Decimal Point
Common Cathode ──[560Ω]── 5V
```

## Usage Examples

### Basic Operations

```bash
# Load all modules
sudo insmod hello_dev.ko
sudo insmod seven_segment.ko
sudo insmod buzzer.ko

# Test buzzer
echo "1" > /dev/buzzer    # Turn ON
sleep 1
echo "0" > /dev/buzzer    # Turn OFF
echo "s" > /dev/buzzer    # Play scale

# Test seven segment
for i in {0..9}; do
    echo "$i" > /dev/seven_segment
    sleep 1
done

# Test hello device
echo "Test message" > /dev/hello_dev
cat /dev/hello_dev
```

### Interactive Testing

```bash
# Run comprehensive test
./test_all

# Follow menu prompts:
# 1. Test Buzzer
# 2. Test Seven Segment (0-9)
# 3. Test Hello Device  
# 4. Exit
```

## Error Handling

The drivers implement comprehensive error handling:

- **GPIO Initialization Failures**: Proper cleanup and error reporting
- **Device Creation Failures**: Rollback of partial initialization
- **User Input Validation**: Invalid data rejection with appropriate error codes
- **Resource Management**: Proper cleanup on module unload

## Debugging

### Kernel Log Messages

Monitor kernel messages during operation:

```bash
# Watch kernel messages in real-time
sudo dmesg -w

# Filter for specific drivers
dmesg | grep -E "(buzzer|seven_segment|hello_dev)"
```

### Common Issues

1. **Permission Denied**: Ensure proper permissions on device files
   ```bash
   sudo chmod 666 /dev/buzzer /dev/seven_segment /dev/hello_dev
   ```

2. **GPIO Already in Use**: Check if pins are used by other drivers
   ```bash
   cat /sys/kernel/debug/gpio
   ```

3. **Module Loading Fails**: Check kernel compatibility and headers

## Technical Implementation Details

### Memory Management
- Static allocation for device structures
- Proper cleanup in exit functions
- No dynamic memory allocation in critical paths

### Concurrency
- Single writer/reader model
- No explicit locking (suitable for single-user scenarios)
- Atomic GPIO operations

### Performance Considerations
- Software PWM timing precision using `udelay()`
- Minimal interrupt latency impact
- Efficient GPIO descriptor usage

## License and Author

- **License**: GPL (GNU General Public License)
- **Author**: (DungPV) <dungpv.294@gmail.com>
- **Description**: Educational Linux kernel device drivers for GPIO control

## References

- Linux Kernel Documentation: GPIO Descriptor Interface
- Linux Device Drivers, 3rd Edition
- Raspberry Pi GPIO Programming Guide

---

*This project is designed for educational purposes to demonstrate Linux kernel module development and GPIO control on embedded systems.*