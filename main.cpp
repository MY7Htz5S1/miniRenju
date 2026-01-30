#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#ifdef _WIN32
#include <Windows.h>
#pragma comment(lib, "winmm.lib")
#else
#include <cstdlib>
#endif
using namespace std;

constexpr int board_size = 15;
vector<vector<char>> board(board_size, vector<char>(board_size, '.'));
vector<vector<int>> score(board_size, vector<int>(board_size, 0));
vector<pair<int, int>> player_moves;
vector<pair<int, int>> ai_moves;
int dx[4] = {1, 1, 0, -1};
int dy[4] = {0, 1, 1, 1};
bool ai_moves_first;
bool get_suggested_move;

void game_init() {
  for (int i = 0; i < board_size; i++)
    for (int j = 0; j < board_size; j++)
      board[i][j] = '.';
  for (int i = 0; i < board_size; i++)
    for (int j = 0; j < board_size; j++)
      score[i][j] = 0;
  player_moves.clear();
  ai_moves.clear();
}

void play_music(const string s) {
#ifdef _WIN32
  if (s == "START") {
    mciSendString("close START", 0, 0, 0);
    mciSendString("open ./resources/start.mp3 alias START", 0, 0, 0);
    mciSendString("play START", 0, 0, 0);
  } else if (s == "WIN") {
    mciSendString("close WIN", 0, 0, 0);
    mciSendString("open ./resources/win.mp3 alias WIN", 0, 0, 0);
    mciSendString("play WIN", 0, 0, 0);
  } else if (s == "LOSE") {
    mciSendString("close LOSE", 0, 0, 0);
    mciSendString("open ./resources/lose.mp3 alias LOSE", 0, 0, 0);
    mciSendString("play LOSE", 0, 0, 0);
  } else if (s == "DOWN") {
    mciSendString("close DOWN", 0, 0, 0);
    mciSendString("open ./resources/place_piece.mp3 alias DOWN", 0, 0, 0);
    mciSendString("play DOWN", 0, 0, 0);
  } else if (s == "INVALID") {
    mciSendString("close INVALID", 0, 0, 0);
    mciSendString("open ./resources/invalid.mp3 alias INVALID", 0, 0, 0);
    mciSendString("play INVALID", 0, 0, 0);
  } else if (s == "SELECT") {
    mciSendString("close SELECT", 0, 0, 0);
    mciSendString("open ./resources/select.mp3 alias SELECT", 0, 0, 0);
    mciSendString("play SELECT", 0, 0, 0);
  }
#else
  string cmd = "afplay ./resources/";
  if (s == "START")
    cmd += "start.mp3";
  else if (s == "WIN")
    cmd += "win.mp3";
  else if (s == "LOSE")
    cmd += "lose.mp3";
  else if (s == "DOWN")
    cmd += "place_piece.mp3";
  else if (s == "INVALID")
    cmd += "invalid.mp3";
  else if (s == "SELECT")
    cmd += "select.mp3";
  else
    return;

  cmd += " > /dev/null 2>&1 &";
  system(cmd.c_str());
#endif
}

void save_game(const string &filename) {
  // 保存棋盘和当前回合玩家信息到文件
  ofstream file(filename);
  if (!file) {
    cout << "Error saving the game!" << endl;
    play_music("INVALID");
    return;
  }

  // 保存棋盘
  for (int i = 0; i < board_size; i++) {
    for (int j = 0; j < board_size; j++) {
      file << board[i][j] << " ";
    }
    file << endl;
  }

  // 保存玩家和AI的移动
  file << player_moves.size() << endl;
  for (int i = 0; i < player_moves.size(); i++) {
    file << player_moves[i].first << " " << player_moves[i].second << endl;
  }

  file << ai_moves.size() << endl;
  for (int i = 0; i < ai_moves.size(); i++) {
    file << ai_moves[i].first << " " << ai_moves[i].second << endl;
  }

  cout << "Game saved successfully!" << endl;
}

bool load_game(const string &filename) {
  // 加载棋盘和当前回合玩家信息
  ifstream file(filename);
  if (!file) {
    cout << endl
         << "Error loading the game! Please enter '1' or '2' to start a new "
            "game."
         << endl;
    play_music("INVALID");
    return false;
  }

  // 读取棋盘状态
  for (int i = 0; i < board_size; i++) {
    for (int j = 0; j < board_size; j++) {
      file >> board[i][j];
    }
  }

  // 读取玩家和AI的移动
  int moves_count;
  file >> moves_count;
  player_moves.clear();
  for (int i = 0; i < moves_count; i++) {
    int x, y;
    file >> x >> y;
    player_moves.emplace_back(x, y);
  }

  file >> moves_count;
  ai_moves.clear();
  for (int i = 0; i < moves_count; i++) {
    int x, y;
    file >> x >> y;
    ai_moves.emplace_back(x, y);
  }

  cout << "Game loaded successfully! Press Enter to continue." << endl;
  cin.ignore();
  cin.get();
  return true;
}

bool is_valid(const int x, const int y) // 判断是否为合法落子位置
{
  return x >= 0 && x < board_size && y >= 0 && y < board_size;
}

bool check_win(const int x, const int y, const char player) // 判断是否获胜
{
  for (int i = 0; i < 4; i++) // 检查4个方向
  {
    int cnt = 1;
    for (int j = 1; j < 5; j++) // 检查正向
    {
      const int _x = x + j * dx[i], _y = y + j * dy[i];
      if (is_valid(_x, _y) && board[_x][_y] == player)
        cnt++;
      else
        break;
    }
    for (int j = 1; j < 5; j++) {
      const int _x = x - j * dx[i], _y = y - j * dy[i];
      if (is_valid(_x, _y) && board[_x][_y] == player)
        cnt++;
      else
        break;
    }
    if (cnt >= 5)
      return true;
  }
  return false;
}

bool is_draw() {
  for (int x = 0; x < board_size; x++) {
    for (int y = 0; y < board_size; y++) {
      if (board[x][y] == '.') {
        return false; // 仍有空位，非平局
      }
    }
  }
  return true; // 没有空位，平局
}

void clear_screen() // 清空屏幕
{
#ifdef _WIN32
  system("cls");
#else
  system("clear");
#endif
}

void print_banner() {
  cout << "RRRR    EEEEE   N   N   JJJ   U   U" << endl;
  cout << "R   R   E       NN  N     J   U   U" << endl;
  cout << "RRRR    EEEE    N N N     J   U   U" << endl;
  cout << "R  R    E       N  NN   J J   U   U" << endl;
  cout << "R   R   EEEEE   N   N   JJJ   UUUUU" << endl;
  cout << endl << endl;
}

void print_menu() {
  cout << "Welcome to Renju Game." << endl << endl;
  cout << "Player is 'O', AI is 'X'." << endl << endl;
  cout << "The player who connects five pieces in a row wins." << endl << endl;
  cout << "The player who makes a forbidden move loses." << endl << endl;
  cout << "The top left coordinate is (0, 0), and the down right coordinate is "
          "(14, 14)."
       << endl
       << endl;
  cout << endl << endl;
  cout << "This is the main menu." << endl << endl;
  cout << "Enter '1' to move first, '2' to move second, or 'l' to load a saved "
          "game, 'q' to quit: ";
}

void print_board() // 打印棋盘
{
  print_banner();
  cout << "  ";
  for (int i = 0; i < board_size; i++)
    cout << setw(2) << i % 10;
  cout << endl;

  for (int i = 0; i < board_size; i++) {
    cout << setw(2) << i % 10;
    for (int j = 0; j < board_size; ++j) {
      cout << " " << board[i][j];
    }
    cout << endl;
  }
}

int to_num(const string &s) {
  int num = 0;
  for (const char i : s) {
    if (i < '0' || i > '9')
      return INT_MIN;
    num = num * 10 + i - '0';
  }
  return num;
}

pair<int, int> evaluate_direction(const int x, const int y, const char player,
                                  const int dir) {
  int cnt = 0, empty_num = 0;
  for (int i = 1; i <= 4; i++) {
    const int nx = x + i * dx[dir], ny = y + i * dy[dir];
    if (is_valid(nx, ny) && board[nx][ny] == player)
      cnt++;
    else if (is_valid(nx, ny) && board[nx][ny] == '.') {
      empty_num++;
      break;
    } else
      break;
  }
  for (int i = -1; i >= -4; i--) {
    const int nx = x + i * dx[dir], ny = y + i * dy[dir];
    if (is_valid(nx, ny) && board[nx][ny] == player)
      cnt++;
    else if (is_valid(nx, ny) && board[nx][ny] == '.') {
      empty_num++;
      break;
    } else
      break;
  }
  return {cnt, empty_num};
}

bool is_long_connect(const int x, const int y, const char player) {
  for (int i = 0; i < 4; i++) {
    if (evaluate_direction(x, y, player, i).first >= 5) {
      return true;
    }
  }
  return false;
}

bool is_double_three(const int x, const int y, const char player) {
  int three_count = 0;
  for (int i = 0; i < 4; i++) {
    if (evaluate_direction(x, y, player, i).first == 2 &&
        evaluate_direction(x, y, player, i).second == 2) {
      three_count++;
    }
  }
  return three_count >= 2;
}

bool is_double_four(const int x, const int y, const char player) {
  int four_count = 0;
  for (int i = 0; i < 4; i++) {
    if (evaluate_direction(x, y, player, i).first == 3) {
      four_count++;
    }
  }
  return four_count >= 2;
}

bool is_forbidden_move(const int x, const int y, const char player) {
  return is_long_connect(x, y, player) || is_double_three(x, y, player) ||
         is_double_four(x, y, player);
}

void evaluate_position() {
  for (int i = 0; i < board_size; i++)
    for (int j = 0; j < board_size; j++)
      score[i][j] = 0;
  for (int x = 0; x < board_size; x++) {
    for (int y = 0; y < board_size; y++) {
      if (board[x][y] != '.')
        continue;
      for (int dir = 0; dir < 4; dir++) {
        int cnt = 0, empty_num = 0;

        cnt = evaluate_direction(x, y, 'O', dir).first;
        empty_num = evaluate_direction(x, y, 'O', dir).second;
        if (cnt == 1)
          score[x][y] += 10;
        else if (cnt == 2)
          score[x][y] += (empty_num == 2) ? 50 : 30;
        else if (cnt == 3)
          score[x][y] += (empty_num == 2) ? 1000 : 60;
        else if (cnt == 4)
          score[x][y] = 20000;

        cnt = evaluate_direction(x, y, 'X', dir).first;
        empty_num = evaluate_direction(x, y, 'X', dir).second;
        if (cnt == 1)
          score[x][y] += 10;
        else if (cnt == 2)
          score[x][y] += (empty_num == 2) ? 50 : 25;
        else if (cnt == 3)
          score[x][y] += (empty_num == 2) ? 10000 : 55;
        else if (cnt == 4)
          score[x][y] = 1000000;

        if (ai_moves_first && is_forbidden_move(x, y, 'X')) {
          if (score[x][y] < 1000000 && !get_suggested_move)
            score[x][y] = INT_MIN;
        } else if (!ai_moves_first && is_forbidden_move(x, y, 'O'))
          if (score[x][y] < 1000000)
            score[x][y] = INT_MIN;
      }
    }
  }
}

pair<int, int> get_ai_move() {
  evaluate_position();
  int max_score = -1;
  vector<pair<int, int>> candidate;
  for (int x = 0; x < board_size; x++)
    for (int y = 0; y < board_size; y++) {
      if (board[x][y] != '.')
        continue;
      if (score[x][y] > max_score) {
        max_score = score[x][y];
        candidate.clear();
        candidate.emplace_back(x, y);
      } else if (score[x][y] == max_score)
        candidate.emplace_back(x, y);
    }
  random_device rd;
  mt19937 gen(rd());
  uniform_int_distribution<> dis(0, static_cast<int>(candidate.size() - 1));
  const int index = dis(gen);
  return candidate[index];
}

pair<int, int> get_player_move() {
  string str_x, str_y;
  int x, y;
  while (true) {
    cout << "Your turn, please enter the move coordinates (row column),"
         << endl;
    cout << "'t' to take back a move, 'h' to get a hint, or 'p' to pause : ";
    cin >> str_x;
    if (str_x == "p") {
      clear_screen();
      play_music("SELECT");
      cout << "Game paused!" << endl << endl;
      cout << "Enter 'r' to resume, 's' to save, or 'q' to quit: ";
      string str;
      while (true) {
        cin >> str;
        if (str == "r") {
          clear_screen();
          print_board();
          cout << endl
               << "Your turn, please enter the move coordinates (row column), "
                  "'t' to take back a move: ";
          cin >> str_x;
          break;
        }
        if (str == "q") {
          cout << "Game exited!" << endl;
          exit(0); // 退出游戏
        }
        if (str == "s") {
          save_game("save.txt"); // 保存游戏
          play_music("SELECT");
        } else {
          cout << endl << "Invalid input! Try again: ";
          play_music("INVALID");
        }
      }
    }
    if (str_x == "h") {
      play_music("SELECT");
      get_suggested_move = true;
      pair<int, int> suggested_move = get_ai_move();
      get_suggested_move = false;
      cout << "Suggested move: (" << suggested_move.first << ", "
           << suggested_move.second << ")" << endl;
      cin >> str_x;
    }
    if (str_x == "t") {
      return {INT_MIN, INT_MIN}; // 返回一个特殊值，表示悔棋
    }
    cin >> str_y;
    x = to_num(str_x), y = to_num(str_y);
    if (!is_valid(x, y) || board[x][y] != '.') {
      play_music("INVALID");
      cout << "Invalid move! Try again." << endl;
      continue;
    }
    break;
  }
  return {x, y};
}

int main() {
  clear_screen();
  while (true) {
    game_init();
    print_banner();
    print_menu();
    string move_first;
    char now_turn = 'O';
    while (cin >> move_first) {
      if (move_first == "q") {
        cout << "Game exited!" << endl;
        return 0; // 退出游戏
      }
      if (move_first == "l") {
        if (!load_game("save.txt"))
          continue;
        now_turn = 'O';
        break;
      }
      if (move_first == "1" || move_first == "2") {
        now_turn = stoi(move_first) == 1 ? 'O' : 'X'; // 玩家为"O", 电脑为"X"
        ai_moves_first = now_turn == 'X';
        play_music("START");
        break;
      }
      cout << "Invalid input! Try again: ";
      play_music("INVALID");
    }
    clear_screen();
    print_board();
    int move_cnt = 0;
    int player_x = 0, player_y = 0;
    int ai_x = 0, ai_y = 0;
    bool player_forbidden = false;
    while (true) {
      if (now_turn == 'O') {
        // 玩家回合
        pair<int, int> current = get_player_move();
        if (current.first == INT_MIN && current.second == INT_MIN) {
          if (player_moves.empty()) {
            cout << "No moves to take back!" << endl;
            play_music("INVALID");
            continue;
          }
          board[player_moves[player_moves.size() - 1].first]
               [player_moves[player_moves.size() - 1].second] = '.';
          board[ai_moves[ai_moves.size() - 1].first]
               [ai_moves[ai_moves.size() - 1].second] = '.';
          player_moves.pop_back();
          ai_moves.pop_back();
          clear_screen();
          print_board();
          cout << "Move taken back!" << endl;
          play_music("SELECT");
          continue;
        }
        player_x = current.first;
        player_y = current.second;
        player_moves.emplace_back(player_x, player_y);
        if (!ai_moves_first && is_forbidden_move(player_x, player_y, 'O'))
          player_forbidden = true;
        board[player_x][player_y] = now_turn;
        play_music("DOWN");
        move_cnt++;
        clear_screen();
        print_board();
      } else {
        // AI 回合
        auto now_position = get_ai_move();
        if (move_cnt == 0 && ai_moves_first) {
          now_position = make_pair(7, 7);
        }
        ai_x = now_position.first;
        ai_y = now_position.second;
        ai_moves.emplace_back(ai_x, ai_y);
        board[ai_x][ai_y] = now_turn;
        clear_screen();
        print_board();
        cout << endl
             << "AI places a piece at (" << ai_x << ", " << ai_y << ")" << endl
             << endl;
      }

      // 检查胜负
      if (check_win(player_x, player_y, 'O')) {
        cout << "You win! Congratulations!" << endl;
        play_music("WIN");
        break;
      }
      if (check_win(ai_x, ai_y, 'X')) {
        cout << "AI wins! Game over!" << endl;
        play_music("LOSE");
        break;
      }
      if (player_forbidden) {
        cout << "You make a forbidden move! AI wins! Game over!" << endl;
        play_music("LOSE");
        break;
      }

      // 检查平局
      if (is_draw()) {
        cout << "The game is a draw! No more moves possible." << endl;
        break;
      }

      // 切换玩家
      now_turn = now_turn == 'X' ? 'O' : 'X';
    }
    cout << endl << "Press enter to return to the main menu." << endl;
    cin.ignore();
    cin.get();
    clear_screen();
  }
  return 0;
}
