<div align = "center">
<h1>Data Link Layer Protocols Simulation</h1>
  
![image](https://www.scaler.com/topics/images/selective-repeat-arq-protocol_thumbnail.webp)

![Used lang](https://img.shields.io/badge/Language-cpp-4584b6)

This project is a **Data Link Layer Protocols Simulation** for Computer Networks, implementing and testing the **Selective Repeat protocol** on a noisy channel. The simulation handles errors like modification, loss, duplication, and delay, and incorporates **Byte Stuffing** and **CRC** for framing and error detection.
</div>


## Features

- **Selective Repeat Protocol:** Simulates the transmission of data with sender and receiver windows.
- **Noisy Channel:** Handles various errors (modification, loss, duplication, delay) during message transmission.
- **Byte Stuffing:** Frames messages using special flag and escape characters.
- **CRC Algorithm:** Implements error detection and ensures reliable communication.
- **Real-time Logging:** Outputs detailed logs for message transmission and events.


## System Architecture

### Topology

The system consists of:

- **Nodes:** Two communicating nodes (`Node0` and `Node1`).
- **Coordinator:** Manages initialization and decides the starting node.

### Input

1. **Node Input Files:**  
   Each node reads messages from separate input files:

   - `input0.txt` for `Node0`
   - `input1.txt` for `Node1`

   Each message is prefixed with a 4-bit error code indicating possible errors:

   - **Example:** `1010 Data Link` (Message `Data Link` is modified and duplicated).

2. **Coordinator Input File:**  
   Specifies the starting node and time in `coordinator.txt`:
   - **Format:** `Node_id starting_time`

### Parameters (from `.ini` file)

- **Window size (`WS`):** Default = 4
- **Max sequence number (`SN`):** Default = 7
- **Timeout interval (`TO`):** Default = 10 seconds
- **Processing time (`PT`):** Default = 0.5 seconds
- **Channel delays (`TD`, `ED`, `DD`):** Various default values.
- **Loss probability (`LP`):** Default = 0%

### Output

- A `output.txt` log file detailing transmission events, including:
  - Errors introduced
  - Frames sent and received
  - Timeout events
  - ACK/NACK handling


## Implementation Details

1. **Selective Repeat Protocol:**

   - Sender and receiver windows control frame transmission.
   - Handles errors with retransmissions for timeouts or NACKs.
   - Ends the session upon successful transmission of all messages.

2. **Byte Stuffing:**

   - Frames message payloads using a flag (`$`) and escape character (`/`).

3. **CRC:**

   - Computes parity bytes for error detection.
   - Ensures message integrity during transmission.

4. **Error Handling:**
   - Processes messages affected by modification, loss, duplication, or delay.
   - Simulates out-of-order and delayed deliveries.


## How to Run

1. Clone the repository:
   ```bash
   git clone <repository-url>
   ```
2. Prepare the input files:
   - input0.txt, input1.txt for messages
   - coordinator.txt for initialization
3. Configure parameters in the .ini file (optional, has default values).
4. Compile and run the simulation using **OmnetPP**

## References
- [CUFE - Computer Networks Course - Fall 2024 - Project Document](/Fall%202024-Semester_Computer_Networks_Project.pdf)
- [Selective Repeat Protocol Visualization](https://computerscience.unicam.it/marcantoni/reti/applet/SelectiveRepeatProtocol/selRepProt.html)


