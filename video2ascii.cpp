// 概要: 動画の連番画像をターミナル上で再生可能なアスキーアートに変換します。
// OpenCVというライブラリを使いました。
// あとは事前処理として動画を静止画に分解する作業が必要です。わからなかったらFFmpegとかでググって。
//
// ./[実行ファイル名] [静止画のファイルのパス] みたいにすれば実行できます。少なくとも僕はできました。

#include <iostream>
#include <string>
#include <chrono>
#include <thread>
#include <sstream>

#include <opencv2/opencv.hpp>


// 輝度に応じて配置するための文字セット（暗→明）
// 影絵なので2文字だが、" .:-=+*#%@" のように増やすと表現力が上がると思うよ
const std::string ASCII_CHARS = ".@";

// 出力先のターミナルのサイズ（文字数）
const int TERM_WIDTH = 150;
const int TERM_HEIGHT = 50;

// 元動画のフレームレート
const double FPS = 30.0; // 動画を静止画に分解するときに24fpsでやったからこうなってるけど、ここをいじると再生速度変えられるし、お好みで

/**
 * @brief グレースケールの値をASCII文字に変換する
 * @param gray_value 0-255の輝度値
 * @return 対応するASCII文字
 */
char gray_to_ascii(int gray_value){
  int idx = static_cast<int>((gray_value / 255.0) * (ASCII_CHARS.size() - 1));
  return ASCII_CHARS[idx];
}


int main(int argc, char **argv){
  if(argc != 2){
    std::cerr << "使用方法: " << argv[0] << " 連番画像のパス (例: ./frames/%04d.png)" << std::endl;
    return 1;
  }

  const std::string image_sequence_path = argv[1];
  cv::VideoCapture cap(image_sequence_path, cv::CAP_IMAGES);

  if(!cap.isOpened()){
    std::cerr << "エラー: 連番画像を開けませんでした。パスを確認してください: " << image_sequence_path << std::endl;
    return 1;
  }

  // 1フレームあたりの目標描画時間
  const auto target_duration = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::duration<double>(1.0 / FPS));

  // ターミナルをクリア & カーソルを左上へ移動 (ANSIエスケープシーケンス)
  std::cout << "\033[2J\033[H" << std::flush;

  cv::Mat frame, gray_frame, resized_frame;
  while(cap.read(frame)){
    if(frame.empty()) break;

    const auto frame_start_time = std::chrono::high_resolution_clock::now();

    // フレームをリサイズ & グレースケール化
    cv::resize(frame, resized_frame, cv::Size(TERM_WIDTH, TERM_HEIGHT));
    cv::cvtColor(resized_frame, gray_frame, cv::COLOR_BGR2GRAY);

    // std::stringstreamで高速に文字列を生成
    std::stringstream ss;
    for(int i = 0; i < gray_frame.rows; ++i){
      for(int j = 0; j < gray_frame.cols; ++j){
        ss << gray_to_ascii(gray_frame.at<uchar>(i, j));
      }
      ss << '\n';
    }

    // カーソルを左上に戻してからアスキーアートを出力
    std::cout << "\033[H" << ss.str() << std::flush;

    const auto frame_end_time = std::chrono::high_resolution_clock::now();
    const auto processing_time = std::chrono::duration_cast<std::chrono::microseconds>(frame_end_time - frame_start_time);

    // フレームレートを維持するために、処理が早く終わった分だけ待機
    const auto sleep_duration = target_duration - processing_time;
    if(sleep_duration > std::chrono::microseconds(0)){
      std::this_thread::sleep_for(sleep_duration);
    }
  }

  cap.release();
  return 0;
}
