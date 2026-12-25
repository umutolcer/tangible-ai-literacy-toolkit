# Tangible AI Literacy Toolkit

A table you can touch to see how an AI makes decisions, and why it can be very sure and still wrong.

I built the hardware and wrote the firmware. Then, together with my team, I ran a user study with 20 people to see if it helps them understand AI better.

<p>
  <img src="images/hardware_1.jpg" width="35%" alt="The table in use, with cards, consent forms and answer sheets around it">
  <img src="images/hardware_2.jpg" width="62%" alt="Under the table: four RC522 readers, an ESP32 and the wiring">
</p>

Left: the table in use. Right: the electronics under it.

## The idea

When an AI says "I am 88% sure", most of us just believe it. We don't see what data it learned from, or if a person checks its answers.

So I turned these hidden parts into real objects. You put cards on the table for the training data, the model, the photo and the human check. A slider sets how sure the AI must be before its answer is used without asking a person. You change one thing, keep the rest the same, and see right away what happens to the answer.

For example, a model that only saw daytime photos looks at a cat at night. It says "dog" and it is 88% sure. If you move the slider above 88%, the decision goes to a person and the mistake is caught.

![The night cat example on the screen](images/task1_night_photo.png)

The night cat example. The screen is in Turkish because our participants were Turkish speakers: "Köpek" means dog, "Güven" means confidence. The AI is simulated with fixed answers, so everyone sees the same results.

## The hardware

![How the parts connect](images/architecture.png)

* An ESP32 board
* Four RC522 NFC readers, one under each card slot
* 12 NFC tags inside the cards and tokens
* A slide potentiometer for the confidence level
* A plywood board with printed zones

The four readers share one SPI bus. The ESP32 checks which card is in which slot, reads the slider, and sends every change over USB as a short JSON line. A web page reads it with Web Serial and updates the screen.

| Signal | ESP32 pin |
|---|---|
| SCK, MISO, MOSI (shared) | 18, 16, 17 |
| Reset (shared) | 15 |
| Data reader | 5 |
| Photo reader | 4 |
| Model reader | 21 |
| Human check reader | 6 |
| Slider | 7 |

One problem I had to solve: some readers started with their clock stopped. The firmware now resets all four at power on and checks that each one is really running.

## The study with 20 people

10 people used the table and 10 people read a one page sheet with the same content. Both groups had exactly 10 minutes. Everyone signed a consent form and answered the same questions before and after, and we asked new questions one week later.

| Average score | Table | Sheet |
|---|---|---|
| Before (out of 10) | 5.1 | 4.4 |
| After (out of 10) | 7.4 | 6.4 |

* Both groups learned. The table was not clearly better than the sheet overall (difference in gain: p = .64).
* The interesting part was confidence. One week later, all 9 people from the table group who answered knew that a "98% sure" answer can still be wrong. In the sheet group it was 5 out of 10.
* The table got 71.8 out of 100 on the SUS usability scale. The usual average is 68.

This was a small study and people were placed in groups by when they were free, not randomly. The confidence result is also not significant after correcting for multiple tests, so I see it as a hint and not a proof. Next I would like to test it with more people, assign them randomly, and make the card reading more reliable.

More details are in the [report](report/final_report.pdf) (a shortened public copy). To protect the participants, this repository has no individual answers.

## Try it

You don't need the hardware. Download [interface/index.html](interface/index.html), open it in Chrome or Edge, and click the cards.

With the hardware: upload [firmware/main.cpp](firmware/main.cpp) with PlatformIO or the Arduino IDE (it needs the MFRC522 library), open the same page, and press the "Masaya bağlan" (connect) button.

## About

This was a group project for CS 449 Human-Computer Interaction at Sabancı University, Fall 2026.

Hardware and firmware: Umut Ölçer.
Group members: Umut Köprülü, Efe Kaan Baydan, Mehmet Salcan, Alp Pişkin, Alp Eren Gül, Umut Ölçer.

MIT License.
