# ESP32-OLED-Game-of-Life

This project showcases an implementation of Conway's Game of Life on an SSD1306-based OLED display, powered by an ESP32 microcontroller. It is designed to highlight the use of a custom-built OLED driver and the critical role of multithreading and thread synchronization with FreeRTOS. 

![ezgif com-optimize (2)](https://github.com/user-attachments/assets/b330a6ac-f54e-4e12-bb70-048fd24c7d0e)

Note: In the gif you can actually see how the OLED updates its pixles page by page from left to right.

---

### ✨ Key Features

  * **Custom OLED Driver:** The project utilizes a hand-rolled driver for the SSD1306 display, handling low-level I2C communication and framebuffer management. This driver is a separate component of the project, demonstrating a clear separation of concerns.
  * **Multithreaded Architecture:** The application leverages **FreeRTOS** to run two independent tasks on separate CPU cores:
      * **`game_of_life_task`:** This task is responsible for the core simulation logic. It calculates the state of the next generation of cells based on the Game of Life rules.
      * **`update_display_task`:** This task is dedicated to rendering the framebuffer to the physical OLED display, ensuring a consistent and smooth refresh rate.
  * **Thread Safety:** To prevent race conditions and data corruption, the two tasks communicate and share resources using **FreeRTOS synchronization primitives**:
      * A **mutex (`frame_buffer_mutex`)** is used to protect the shared framebuffer. This ensures that only one task can modify or read from the framebuffer at a time, preventing the simulation logic from overwriting the display data mid-update, and vice versa.
      * A **binary semaphore (`s_display_update_available`)** is used to signal between tasks. The `game_of_life_task` gives this semaphore after it has finished calculating a new frame, notifying the `update_display_task` that new data is available to be displayed. This decoupling ensures that the display update task only runs when there's a new frame to show, optimizing performance.

---

### 🛠️ Building and Running

This project requires the [ESP-IDF (Espressif IoT Development Framework)](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/get-started/index.html) to be installed and configured.

1.  **Clone the repository:**
    ```bash
    git clone https://github.com/your-username/your-repo-name.git
    cd your-repo-name
    ```
2.  **Build the project:**
    ```bash
    idf.py build
    ```
3.  **Flash the firmware:**
    ```bash
    idf.py -p /dev/ttyUSB0 flash
    ```
4.  **Monitor serial output:**
    ```bash
    idf.py -p /dev/ttyUSB0 monitor
    ```
