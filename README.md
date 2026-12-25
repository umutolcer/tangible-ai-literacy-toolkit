# Tangible AI Literacy Toolkit

A table with NFC cards and a slider that lets students change the parts of an AI system with their hands and see what happens, tested in a 20-person user study.

Course project for CS 449/549 Human-Computer Interaction, Sabancı University, Fall 2026 (Group 5). Hardware and firmware: Umut Ölçer.

![The table in use with the web interface](images/hardware_1.jpg)

![Underside of the table: four RC522 readers and the ESP32](images/hardware_2.jpg)

![Architecture](images/architecture.png)

## What it does

The table has four NFC slots: training data, photo, model and human oversight. Each card or token has an NFC tag. When a student places, swaps or removes a card, an ESP32 reads it and sends it to a web page over USB. A slide potentiometer sets the confidence threshold (50 to 100 percent). The page shows the AI's answer, how sure it is compared with the threshold, the true answer, and a short "Why?" explanation. The AI is simulated with a fixed table of 24 cases, so every participant sees the same results. Five guided tasks walk the student through confident errors, human review, unbalanced data, fixing the data and the limits of a model.

## Hardware

| Part | Qty | Notes |
|---|---|---|
| ESP32 board with two USB-C ports | 1 | USB to the laptop |
| RC522 (MFRC522) NFC reader | 4 | One under each slot, 3.3 V |
| NTAG213 NFC tags | 12 | One in each card or token |
| 10 kΩ slide potentiometer | 1 | Confidence threshold |
| Plywood board with printed zones | 1 | Readers at least 10 cm apart |
| Laptop with Chrome or Edge | 1 | Web Serial API |

Wiring, taken from `firmware/main.cpp`:

| Signal | ESP32 GPIO |
|---|---|
| SPI SCK (shared) | 18 |
| SPI MISO (shared) | 16 |
| SPI MOSI (shared) | 17 |
| RST (shared by all 4 readers) | 15 |
| SS / SDA, data reader | 5 |
| SS / SDA, photo reader | 4 |
| SS / SDA, model reader | 21 |
| SS / SDA, oversight reader | 6 |
| Slider wiper (analog in) | 7 |

The slider ends go to 3V3 and GND. The four readers share the SPI bus and the reset line; each has its own select pin. At start-up the firmware pulls RST low for 20 ms to reset all readers, then checks that each reader answers and that its clock runs.

Cards and tokens (the UID list is in `firmware/main.cpp`):

| Slot | Codes |
|---|---|
| Data | V1 daytime only, V2 day + night, V3 mostly dogs |
| Photo | G1 day cat, G2 night cat, G3 day dog, G4 day rabbit |
| Model | M1 simple, M2 advanced |
| Oversight | D1 fully automatic, D2 ask a human if unsure, D3 human approves every decision |

## Run it on the hardware

### 1. Flash the firmware

The firmware is one Arduino C++ file and needs the MFRC522 library.

PlatformIO: create a project for your ESP32 board, put `main.cpp` in `src/`, and add the library:

```ini
[env:esp32]
platform = espressif32
framework = arduino
board = <your ESP32 board>
monitor_speed = 115200
lib_deps = miguelbalboa/MFRC522
```

Then run `pio run -t upload`.

Arduino IDE: install the ESP32 board package and the "MFRC522" library (Library Manager), open `main.cpp` (rename it to `firmware.ino` inside a folder called `firmware`), choose your board and port, and upload. The firmware writes to both `Serial` (native USB) and `Serial0`, so if your board has a native USB port, set "USB CDC On Boot" to Enabled.

Close any serial monitor before you open the web page; only one program can use the port.

### 2. Open the interface

1. Open `interface/index.html` in Chrome or Edge (as a local file). The interface is in Turkish.
2. Click "Masaya bağlan" (connect to the table) and choose the ESP32's port. The status line shows how many of the 4 readers are ready.
3. Place V1, M2 and G1 on the table, or click "Başlangıç düzenini kur" (set up the start layout). Task 1 starts.
4. Follow the task card on the right and press "Sonraki görev" (next task) after each task.

### Serial message format

115200 baud, one JSON object per line. Keys are in Turkish.

```
{"t":"okuyucu","slot":"veri","durum":"hazir"}                         reader status at start-up: hazir (ready) | uyku (clock stopped) | yok (not found)
{"t":"kart","slot":"veri","uid":"04:EA:67:DA:6D:71:80","kod":"V2"}    card placed (kod is null for an unknown tag)
{"t":"kart","slot":"veri","uid":null}                                  slot emptied
{"t":"surgu","ham":2730}                                               slider, raw 0-4095 (on change and every 2 s)
```

`slot` is one of `veri` (data), `fotograf` (photo), `model`, `denetim` (oversight). A card counts as removed after it is missed in 4 read rounds in a row. The slider value is smoothed and sent when it changes by more than 40 units. The page maps 0-4095 to a 50-100 percent threshold. After connecting, the page sends `?` and the board sends the state of every slot again.

### Without hardware

The same page works without the board. Click a card to place it, click it again to remove it, and drag the on-screen slider. If a reader shows `uyku` or `yok`, press the board's reset button. A new or replaced tag can be taught from the page; it is saved in that browser.

## Screenshots

![Task 1](images/task1_night_photo.png)
Task 1. The model learned only from daytime photos and calls a night cat a dog, 88 percent sure.

![Task 2](images/task2_human_oversight.png)
Task 2. With "ask a human if unsure" and the threshold raised above 88 percent, the decision goes to a person and the error is caught.

![Task 3](images/task3_unbalanced_data.png)
Task 3. With mostly-dog data and the simple model, even a daytime cat is called a dog.

![Task 4](images/task4_fix_the_data.png)
Task 4. With day and night photos in the data, the night cat is recognised correctly.

![Task 5](images/task5_find_the_limit.png)
Task 5. A rabbit: the model only knows cats and dogs, so it still picks one of them.

## User study

We compared the toolkit with reading a one-page information sheet that had the same four concepts and the same examples.

- Participants: 20 university students with no AI coursework, 10 per condition (between-subjects).
- Learning time: exactly 10 minutes in both groups.
- Measures: 10 concept questions before and after learning, 3 new cases after learning, 5 new questions one week later (19 of 20 answered), raw NASA-TLX (both groups), SUS (toolkit group), and the toolkit group's answers on the five task sheets.
- During development: an online pilot (n = 4) and an expert review with Nielsen's 10 heuristics (severity 0-4).
- Analysis: Wilcoxon signed-rank tests within groups, two-sided Mann-Whitney U tests between groups, rank-biserial r. Code: `analysis/analysis.py`.

Results (group means):

| Measure | Toolkit | Sheet | Between groups |
|---|---|---|---|
| Concept score before (0-10) | 5.1 | 4.4 | p = .47 |
| Concept score after (0-10) | 7.4 | 6.4 | p = .49 |
| Gain | 2.3 | 2.0 | U = 56.5, p = .64, r = 0.13 |
| New cases (0-3) | 2.2 | 2.0 | p = .50 |
| One week later, % correct | 69 (n = 9) | 65 (n = 10) | p = .74 |
| NASA-TLX (0-100) | 33.7 | 33.9 | p = .88 |

- Both groups improved from before to after (toolkit p = .010, sheet p = .008), but the toolkit did not lead to significantly more learning than the sheet.
- SUS for the toolkit was 71.8 (SD 11.4); 7 of 10 participants scored above 68. Toolkit participants recorded 46 of 50 tasks correctly.
- Exploratory finding: on the three questions about confidence and the human-review threshold, the toolkit group improved more (+30, +30 and +50 percentage points against +10, +20 and +20). Summed over the three items the difference was not significant (1.1 vs 0.5 points, U = 68, p = .16). One week later, all 9 toolkit participants who answered knew that a "98% sure" answer can be wrong, against 5 of 10 in the sheet group (Fisher's exact p = .033, not significant after Bonferroni correction).

![Confidence and threshold items](images/confidence_items.png)

- Expert review: learning by trial and error helped most; problems were no help section (severity 4), task success not shown clearly (3) and card reading at times unreliable (3).
- Changes from the evaluation: after the pilot, where 2 of 4 people still believed the confident wrong answer, the true answer is shown next to every AI answer. The next version needs a help panel, per-task success feedback and more reliable card readers.

Limitations: small groups (only large differences could be detected), participants were assigned to groups by availability rather than at random (the groups were similar at the start), touch and live feedback were tested together, and the AI is simulated with cat and dog examples only. Full details are in `report/final_report.pdf`.

Privacy: participants signed a consent form and were told that results would be reported only as group data. Answer sheets carried codes only. This repository contains no per-participant data, so `analysis/analysis.py` will not run without the data file, which is not public.

## Demo video

[YouTube link](https://www.youtube.com/) (to be added)

## Repository

```
firmware/          ESP32 firmware (main.cpp)
interface/         web interface, one HTML file
images/            photos, architecture, screenshots, figure
study-materials/   blank forms used in the study (mostly Turkish)
analysis/          scoring and statistics script
report/            final report (per-participant figures removed)
```

## Team

| Member | Main contributions |
|---|---|
| Umut Köprülü (lead) | Coordination, ethics form and submissions, consent forms, study sessions |
| Efe Kaan Baydan | User interviews and persona, guided-task design, browser prototype, study sessions |
| Mehmet Salcan | Information sheet, live demo |
| Alp Pişkin | Study protocol and research question, parts list, consent form draft, study sessions |
| Alp Eren Gül | Test questions and measures (SUS, NASA-TLX), data transcription and statistical analysis |
| Umut Ölçer | Hardware design and build, ESP32 firmware, NFC/USB integration, pilot and expert review, design iteration, report writing |

## License

MIT, see `LICENSE`.
