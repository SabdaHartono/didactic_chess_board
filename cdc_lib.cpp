#include <stdint.h>
#include <Arduino.h>

#define REQ_STAT1 134
#define REQ_STAT2 136
#define OK_TO_PLAY 138
#define READY_TO_START 140

#define _start_white 130
#define _start_black 131
#define _start_this_pos_white 132
#define _start_this_pos_black 133
#define _tx_board1 135
#define _tx_board2 139

//pin on banana pi pico hard ware
//# define buzzer 3

//pin on esp32 c3 luatos
# define buzzer 12

extern void out_led(uint8_t square, uint8_t color);
extern void outled2(uint8_t led_bit);
extern uint8_t scan_board(uint8_t color);
extern void draw_matrix(uint8_t from, uint8_t color, uint8_t* led_matrix);
extern void display_matrix(uint8_t* led_matrix, uint16_t n);

extern void start_game(void);
extern void move_gen(void);
extern int make_move(int move_from, int move_to, int move_bit);
extern uint8_t is_incheck(void);

extern void shift_register(uint16_t shift_data);
extern void chess_ble_init(void);
extern void eboard_init(void);
void fen_to_board(const char* fen);

extern uint8_t _buzzer_count, _mode, InputFrom, InputTo;
extern uint8_t  _central_move_from, _central_move_to, _status;
extern uint8_t _board_mode, _orientation, selected_square;
extern uint8_t king_b, king_w, gilir;
extern uint8_t enpass, cast, fifty;
extern int _running_led;
extern uint8_t board[], move_list[], led_moves[];
extern int list_idx;
extern uint32_t _time_limit;
extern boolean wait_release;


//debug
//uint8_t debug_num[10];
uint8_t cdc_buffer[40], last_move[6];
const uint8_t _piece_list[] = {0x01, 0x02, 0x0b, 0x0c, 0x0d};
uint8_t _host_color, _client_color, err_code, game_over, _promotion;

void cdc_init(void){
  _central_move_from = 136;
  _status = 0;
  _buzzer_count = 0;
  _orientation = 0x20;
  _board_mode = 2; //default play on line
  game_over = 0;
  InputTo = 136;
}

void start_game(void){
  const char* fen_code = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w";
  //debug
  //int i, j;
  fen_to_board(fen_code);
  //debug
  /*
  for (j = 0; j < 64; j = j + 8){
    for (i = 0; i < 8; i++){
      debug_num[i] = board[j+i];
    }
    debug_num[8] = 254;
    Serial.write(debug_num, 9);
  }
  */

  enpass = 0x0f;
  cast = 0xf0;
  fifty = 0;
  _central_move_from = 136;
  _buzzer_count = 0;
  game_over = 0;
  InputTo = 136;
}

//procedure for serial data
void cek_buffer(void){
   uint8_t data_header, i, j, k, idx, incomingByte, Cast;
   uint8_t move_bit;
   static uint8_t buffer_idx, found;

  //peripheral has moved
  if ( InputTo != 136){
    last_move[1] = last_move[3];
    last_move[2] = last_move[4];
    last_move[3] = InputFrom;
    last_move[4] = InputTo;
    last_move[5] = 254;

    InputTo = 136;
    Serial.write(last_move, 6);
    Serial.flush();
  }

  if ((_status == 0) && game_over && (last_move[0] != READY_TO_START)){
    last_move[0] =  READY_TO_START; //ready to start game
    last_move[5] = 254;
    Serial.write(last_move, 6);
    Serial.flush();
  }

  while (Serial.available() > 0){
    incomingByte = Serial.read();
    if (buffer_idx < 40){
      cdc_buffer[buffer_idx] = incomingByte;
    }
    else {buffer_idx = 0; found = 0; break;}
    //end of data
    if (incomingByte == 254){found = 1; break;}
     buffer_idx++;
  }

  if (found == 0){return;}

  data_header = cdc_buffer[0];

  
  if (data_header & 0x40){
    game_over = 0;
    if (data_header & 0x08){game_over = 1;} //draw
    if (data_header & 0x10){game_over = 2;} //check mate


    if ((last_move[1] == cdc_buffer[1]) && (last_move[2] == cdc_buffer[2]) && (last_move[3] == cdc_buffer[3]) && (last_move[4] == cdc_buffer[4])){
      //client not move yet
      Serial.write(last_move, 6);
    }
    else if ((last_move[1] == cdc_buffer[3]) && (last_move[2] == cdc_buffer[4])){ //client move
      Serial.write(last_move, 6);
    }
    else if  ((last_move[3] == cdc_buffer[1]) && (last_move[4] == cdc_buffer[2])){ //host new move
    	_central_move_from = cdc_buffer[3];
		  _central_move_to = cdc_buffer[4];
      _promotion = data_header & 0x07;
      if ((_promotion < 2) || (_promotion == 5)){
        _promotion = 0;
      }
      else {_promotion-- ;}

      last_move[0] = data_header;
			last_move[1] = last_move[3];
			last_move[2] = last_move[4];
			last_move[3] = _central_move_from;
			last_move[4] = _central_move_to;
			last_move[5] = 254;

       
      if (_central_move_from != 136){ //move exist
        found = false;
        for (i = 0; i < list_idx; i += 3){
          if ((_central_move_from == move_list[i]) && (_central_move_to == move_list[i+1])){
            found = true;
            move_bit = move_list[i + 2];
            break;
          }
        }

        //todo: handle if found = false
        make_move(_central_move_from, _central_move_to, move_bit);

        if (move_bit & 0x20){  //promotion
          if (_promotion){ //under promotion
            board[InputTo] = _piece_list[_promotion] | (gilir ^ 0x30);
          }
          else {last_move[0] = 69;} //promotion to queen
        }
        _promotion = 0;

        Serial.write(last_move, 6);

	      move_gen();
        digitalWrite(buzzer, HIGH);
        _buzzer_count = 1;
        _time_limit = millis() + 500;

      }
    }
    else { //device data error (todo device data error handler)
      err_code = 12;
    }
  }
  else if (data_header == 128){ //ilegal move by device (todo ilegal move handler)
	   err_code = 12;
  }
  else if (data_header == _tx_board1) { //receive board status1
   	j = 1;
   	for (i = 0; i < 32; i++){
      board[i] = cdc_buffer[j];
   	  j++;
   	}

    last_move[0] = REQ_STAT2; //request board status2
    last_move[5] = 254;
    Serial.write(last_move, 6);
  }
	else if (data_header == _tx_board2){ //receive board status2
	  j = 1;
	  for (i = 32; i < 64; i++){
	  	board[i] = cdc_buffer[j];
	  	j++;
	  }

    enpass = cdc_buffer[33];
	  cast = cdc_buffer[34];
	  fifty = cdc_buffer[35];
	  gilir = cdc_buffer[36];

	  //mencari posisi raja
	  for (i = 0; i < 64; i++){
	  	if (board[i] == 0x26){king_w = i;}
	  	if (board[i] == 0x16){king_b = i;}
	  }

    if (gilir == _client_color){_status = 1;} else {_status = 3;}

    move_gen();

    last_move[0] = OK_TO_PLAY; //ok to play
    last_move[1] = 136;
    last_move[2] = 136;
    last_move[3] = 136;
    last_move[4] = 136;
    last_move[5] = 254;
    Serial.write(last_move, 6);
    Serial.flush();
    last_move[0] = 65; //in game

    if (_orientation == 0x20){out_led(0x38, 0x20);} else {out_led(0x00, 0x20);}
    digitalWrite(buzzer, 1);
	  delay(1000);
    digitalWrite(buzzer, 0);
	  shift_register(0xffff);
	}
	else if (data_header == _start_white){ //start game  client white
		err_code = 0;
    game_over = 0;
    _client_color = 0x20;
    _host_color = 0x10;
    if (_board_mode == 1){_orientation = _client_color;}
    if (_board_mode == 2){_orientation = 0x20;}
    _central_move_from = 136;
    InputTo = 136;

    start_game();
		move_gen();

    last_move[0] = OK_TO_PLAY; //ok to play
    last_move[1] = 136;
    last_move[2] = 136;
    last_move[3] = 136;
    last_move[4] = 136;
    last_move[5] = 254;
    Serial.write(last_move, 6);
    Serial.flush();
    last_move[0] = 65; //in game

    if (_orientation == 0x20){
      outled2(128);
      shift_register(0xfffa);
    }
    else {
      outled2(128);
      shift_register(0xafff);
    }

    digitalWrite(buzzer, 1);
	  delay(1000);
    digitalWrite(buzzer, 0);
	  outled2(0);
    shift_register(0xffff);
    _status = 1;
	}
	else if (data_header == _start_black){ //start game client black
		err_code = 0;
    game_over = 0;
    _client_color = 0x10;
    _host_color = 0x20;
    if (_board_mode == 1){_orientation = _client_color;}
    if (_board_mode == 2){_orientation = 0x20;}
    _central_move_from = 136;
    InputTo = 136;

    start_game();
		move_gen();

    last_move[0] = OK_TO_PLAY; //ok to play
    last_move[1] = 136;
    last_move[2] = 136;
    last_move[3] = 136;
    last_move[4] = 136;
    last_move[5] = 254;
    Serial.write(last_move, 6);
    Serial.flush();
    last_move[0] = 65; //in game

    if (_orientation == 0x20){
      outled2(128);
      shift_register(0xfffa);
    }
    else {
      outled2(128);
      shift_register(0xafff);
    }
    
    digitalWrite(buzzer, 1);
	  delay(1000);
    digitalWrite(buzzer, 0);
     outled2(0);
    shift_register(0xffff);
    _status = 3;
	}
	else if (data_header == _start_this_pos_white){ //start game from this position, client white
    err_code = 0;
    game_over = 0;
    _client_color = 0x20;
    _host_color = 0x10;
    if (_board_mode == 1){_orientation = _client_color;}
    if (_board_mode == 2){_orientation = 0x20;}
    _central_move_from = 136;
    InputTo = 136;
    last_move[0] = REQ_STAT1; //request board status1
    last_move[5] = 254;
    Serial.write(last_move, 6);
    Serial.flush();
	}
  else if (data_header == _start_this_pos_black){ // start game from this position, client black
    err_code = 0;
    game_over = 0;
    _client_color = 0x10;
    _host_color = 0x20;
    if (_board_mode == 1){_orientation = _client_color;}
    if (_board_mode == 2){_orientation = 0x20;}
    _central_move_from = 136;
    InputTo = 136;
    last_move[0] = REQ_STAT1; //request board status1
    last_move[5] = 254;
    Serial.write(last_move, 6);
    Serial.flush();
  }

  found = 0;
  buffer_idx = 0;
}

void select_feature(uint8_t square){
  switch (square){
    case 0x13:
      _promotion = 1;
      if (_status != 0){_status = 1;}
      digitalWrite(buzzer, HIGH);
      out_led(square, 0x20);
       _time_limit = millis() + 500;
      _buzzer_count = 4;
      break;
    case 0x1b:
      _promotion = 2;
      if (_status != 0){_status = 1;}
      digitalWrite(buzzer, HIGH);
      out_led(square, 0x20);
      _time_limit = millis() + 500;
      _buzzer_count = 4;
      break;
    case 0x23:
      _promotion = 3;
      if (_status != 0){_status = 1;}
      digitalWrite(buzzer, HIGH);
      out_led(square, 0x20);
       _time_limit = millis() + 500;
      _buzzer_count = 4;
      break;
    case 0x37:
      _board_mode = 2;
      if (_status != 0){_status = 1;}
      _orientation = 0x20;
      digitalWrite(buzzer, HIGH);
      out_led(square, 0x20);
      _time_limit = millis() + 500;
      _buzzer_count = 4;
      break;
    case 0x3f:
      _board_mode = 1;
       if (_status != 0){_status = 1;}
      _orientation = _client_color;
      digitalWrite(buzzer, HIGH);
      out_led(square, 0x20);
      _time_limit = millis() + 500;
      _buzzer_count = 4;
      break;
    case 0x38:
      eboard_init();
      chess_ble_init();
      _mode = 2;
      digitalWrite(buzzer, HIGH);
      out_led(square, 0x20);
      _time_limit = millis() + 500;
      _buzzer_count = 4;
  }

}
  

void board_move_cdc(void){
  uint32_t now;
  uint8_t square, move_bit, file;
  static uint32_t press_time;
  //debug
  //static bool awal = true;
  static bool ilegal = false, long_press = false;

  int i;
  bool found;
  now = millis();
  if (_buzzer_count == 4){
    if (now > _time_limit){
      _buzzer_count = 0;
      digitalWrite(buzzer, LOW);
      shift_register(0xffff);
    };

  }
  else if (_buzzer_count == 1){
    if (now > _time_limit){
      _buzzer_count = 0;
      digitalWrite(buzzer, LOW);
    }
  }
  else if (_buzzer_count == 2){
    if (now > _time_limit){
      _buzzer_count = 1;
      digitalWrite(buzzer, HIGH);
      _time_limit = now + 500;
    }
  }
  else if (_buzzer_count == 3){
    if (now > _time_limit){
      _buzzer_count = 2;
      digitalWrite(buzzer, LOW);
      _time_limit = now + 500;
    }
  }

   //wait square to release (unpress the square)
  if (wait_release){
    square = scan_board(0x20);
    if (square == 64){
      wait_release = false;
      long_press = false;
    }
    else {
      if (selected_square != 64){out_led(selected_square, _orientation);}
      if (long_press){
        now = millis();
        if (now > press_time){
          long_press = false;
          select_feature(square);
        }
      }
      return;
    }
  }


 

  switch(_status){
    case 1: //scan for move-from in peripheral turn
      square = scan_board(_orientation);
      if (square == 64){break; } //peripheral do not press any square
      found = false;
      //debug
      /*
      if (awal){
        for (i = 0; i < list_idx; i += 3){
          debug_num[0] = move_list[i];
          debug_num[1] = move_list[i+1];
          debug_num[2] = move_list[i+2];
          debug_num[3] = 254;
          Serial.write(debug_num, 4);
          awal = false;
        }
      }
      */
      
      for (i = 0; i < list_idx; i += 3){ //check if move from legal
        if (square == move_list[i]){
          found = true;
           break;
        }
      }

      if (found){ //move_from legal
        InputFrom = square; //move legal, save move from
        out_led(square, _orientation); //turn on led on square from
        _status = 2; //next state scan for move to
        draw_matrix(InputFrom, _orientation, led_moves);
        ilegal = false;
        wait_release = true;
        selected_square = InputFrom;
      }
      else { //
        digitalWrite(buzzer, HIGH);
        _buzzer_count = 1;
        _time_limit = millis() + 500;
        wait_release = true;
        selected_square = 64;
      }
      long_press = true;
      press_time = millis() + 3000;
      break;

    case 2:
      out_led(InputFrom, _orientation);
      square = scan_board(_orientation);
      //debug
      //awal = true;
      
      if (square == 64) { //peripheral do not press any square
        if (ilegal && (square == 64)){display_matrix(led_moves, 10);}
        break;
      } 

      found = false;
      for (i = 0; i < list_idx; i += 3){ //check if move to legal
        if ((InputFrom == move_list[i]) && (square == move_list[i+1])){
          found = true;
          move_bit = move_list[i + 2];
          break;
        }
      }
      
      if (found){ //legal move
          last_move[0] = 65;
          make_move(InputFrom, square, move_bit);

          if (move_bit & 0x20){  //promotion
          if (_promotion){ //under promotion
            last_move[0] = 65 + _promotion;
            board[square] = _piece_list[_promotion] | (gilir ^ 0x30);
          }
          else {last_move[0] = 69;} //promotion to queen
        }
        _promotion = 0;
        InputTo = square;
        
	      move_gen();
        out_led(InputTo, _orientation);
        _status = 3; //next move host
         
      }
      else if (InputFrom == square){//cancel move
        wait_release = true;
        selected_square = 64;
        _status = 1;
      }
      else { //move not legal
          digitalWrite(buzzer, HIGH);
          _buzzer_count = 1;
          _time_limit = millis() + 500;
          wait_release = true;
          selected_square = 64;
          ilegal = true;
      }
      break;
    
    case 3:
        if (_central_move_from == 136){ //central do not move yet or end game
          if (game_over){
            _status = 0;
            _buzzer_count = 1 ;
            _running_led = 0;
            _time_limit = millis() + 3000 ;
            digitalWrite(buzzer, HIGH);
          }
          break;
        }

        out_led(_central_move_from, _orientation);
        square = scan_board(_orientation);

        if (square == _central_move_from) {
          _central_move_from = 136;
          _status = 4; //next move-to from central central
          break;
        }
        if (square == _central_move_to){
          _central_move_from = 136;
          _status = 5;
          break;
        }

        out_led(_central_move_from, _orientation);
        square = scan_board(_orientation);

        if (square == _central_move_from) {
          _central_move_from = 136;
          _status = 4; //next move-to from central central
          break;
        }
        if (square == _central_move_to){
          _central_move_from = 136;
          _status = 5;
          break;
        }

        out_led(_central_move_to, _orientation);
        square = scan_board(_orientation);

        if (square == _central_move_from) {
          _central_move_from = 136;
          _status = 4; //next move-to from central central
          break;
        }
        if (square == _central_move_to){
          _central_move_from = 136;
          _status = 5;
          break;
        }
        break;
      case 4:
        out_led(_central_move_to, _orientation);
        square = scan_board(_orientation);
        if (square == _central_move_to){
          wait_release = true;
          selected_square = 64;
          if (game_over){
            _status = 0;
            _buzzer_count = 1;
            _running_led = 0;
            _time_limit = millis() + 3000 ;
            digitalWrite(buzzer, HIGH);
          }
          else {
            if (is_incheck()){
              _buzzer_count = 3;
              _time_limit = millis() + 500;
              digitalWrite(buzzer, HIGH);
            }
            _status = 1;
          }

        }
        break;
      case 5:
        wait_release = true;
        selected_square = 64;
        if (game_over){
          _status = 0;
          _buzzer_count = 1;
          _running_led = 0;
          _time_limit = millis() + 3000 ;
          digitalWrite(buzzer, HIGH);
        }
        else {
          if (is_incheck()){
            _buzzer_count = 3;
            _time_limit = millis() + 500;
            digitalWrite(buzzer, HIGH);
          }
            _status = 1;
        }
        break;
      case 0:
        switch(_running_led){
          case 0:
            out_led(0x1c, 0x20);
            break;
          case 1:
            out_led(0x1b, 0x20);
            break;
          case 2:
            out_led(0x23, 0x20);
            break;
          case 3:
            out_led(0x24, 0x20);
            break;
        
        }
        _running_led++; 
        if (_running_led > 3){_running_led = 0;}

        square = scan_board(0x20);
        if(square != 64){ //press any square
          wait_release = true;
          selected_square = 64;
          long_press = true;
          press_time = millis() + 3000;
        }
        
    
  }
}