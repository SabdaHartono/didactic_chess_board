Introduction

Hello every body, i am from Indonesia:

This is a project to create an electronic/computer chess board. I hope many people will copy this projects. To achieve this, I wanted to design a chess board that was as simple as possible (low cost, easy to build), and easy to program in the firmware. Also this chess board is open software and open hardware.

This is one of the simplest electronic chess boards, which is why I named this project a didactic chess board. This project can be used as a didactic tool before someone can design a more sophisticated chess board.

Chess is a board game that has been around for thousands of years. Since the advent of computer games, chess' popularity has waned. Will people no longer play chess? Apparently not, as many people still play chess today. Digital technology seems to be preventing the game from disappearing.

Today, we can play chess online with people around the world 24 hours a day. lichess.org is a free chess server, without even advertising. Around 40,000 people play chess on Lichess at any given time. Over a million chess games are played on Lichess every day. It's incredibly expensive to run, but free to users. This is made possible through donations and the open-source Lichess program, which is powered by volunteers.

Chess is essentially a board game with wooden pieces, but online chess games have shifted the game from the board to a computer or smartphone screen. The pieces are moved using a mouse or touchscreen. It's no surprise that today we find young people who play chess but never use a board. They always play online or against computer. Even now, local and international chess championships still use real boards.

 Since February 2020, Lichess officially launched the Board API (Application Programming Interface), which allows people to play chess using a real board when playing chess online on Lichess. However, after six years, to my knowledge, there is no chess board that is simple, open source, and open hardware like the Didactic Chess Board. Therefore, I hope the Didactic Chess Board will become the "official Lichess board." If we search the GitHub site, there are chess boards that are open source, but not open hardware. We have to buy ready-made boards from the developers. There are also open source and open hardware boards, but not simple.

 If you want to play chess using a real board when playing online or playing chess against the computer and want to make it yourself (DIY), then this project is suitable for you.

MAKE IT SIMPLE
 
We can use reed switch, hall effect sensor, light sensor(LDR), tactile switch ect to detect piece move on electronic chess board. Didactic chess board uses tactile switches, because it is the cheapest and easiest to program firmware.

We avoid too much work in making a chess board. We do not make a chess board from scratch, but rather modify a wooden chess board available in the market, then turn it into an electronic chess board. This didactic chess board uses a Chinese-made wooden foldable chess board. We use a 29 cm chess board Chinese-made goods are now marketed almost worldwide. This makes it easy to find this 29 cm chess board. Even if we can't find one, we can make our own.

Assembling electronic components is much easier and the results are neater when the components are mounted on a PCB. Making your own PCB is not easy, fortunately now we can order PCBs online. The PCB for this project can be ordered from PCB-WAY, a PCB manufacturing company from China. We order the PCB online, then the company will ship the PCB to our home address. We will get a high-quality PCB at a competitive price. You don't need to send the files containing the required design first, because I have done that. Please contact the PCBway website to order the PCB for this project.

MICROCONTROLLER

I am using a development board made by LUATOS, which features an ESP32-C3 microcontroller. I chose the ESP32-C3 because it is the most cost-effective microcontroller for this project. In my home country, Indonesia, the LUATOS board is sold for IDR 40,000—approximately $2. It is an incredibly affordable price for such remarkable capabilities. The ESP32-C3 microcontroller can communicate via a USB port, as well as wirelessly through Bluetooth and Wi-Fi.

Using the LUATOS board, one can implement numerous features for an electronic chessboard, including:

1. Wireless communication via Bluetooth.
2. Wired communication via USB.
3. Communication via Wi-Fi.
4. Integration of a chess engine.
5. And more.

The didactic chessboard I have developed currently supports communication via USB and Bluetooth. Other features—such as Wi-Fi connectivity, chess engine integration, and more—are planned for future implementation. Developing the firmware is the most challenging and costly aspect of the project, requiring a significant amount of time. For this reason, this chessboard project is open-source, allowing everyone to participate in the development of the firmware.


FIRWARE

The firmware is built using the Arduino framework. For Bluetooth communication, I utilized an existing library called `vovagorodok_Arduino_Chess_ble`, while I wrote the code for USB communication myself.
