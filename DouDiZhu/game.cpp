/**************************************************************\
模塊：
類Game -> 鬥地主.exe
文件：
game.cpp
功能：
遊戲类，控制整個遊戲的進行。包含遊戲進行除界面以外的所有元素
作者：
宋保明
修改歷史：
修改人	修改時間	修改内容
-------	-----------	-------------------------------
宋保明	2014.12.5	創建
\**************************************************************/

#include <Windows.h>
#include <fstream>
#include <random>
#include <time.h>
#include <stdexcept>
#include <vector>
#include <map>
#include <set>
#include "winmain.h"
#include "cardgroup.h"
#include "player.h"
#include "cards.h"
#include "scene.h"
#include "game.h"

using namespace std;

Game::Game(HWND hwnd)
: landlord(nullptr)
, curplayer(nullptr)
, lastone(nullptr)
, basescore(0)
, times(0)
, questioned(0)
, hMainWnd(hwnd)
, status(NOTSTART)
, callbegin(0)
{
	for (int i = 0; i < 3; ++i){
		callscore[i] = 0;
		player[i] = new Player(*this);
	}
}

Game::~Game()
{
	for (int i = 0; i < 3; ++i)
		delete player[i];
}
//初始化相關結構
void Game::InitGame()
{
	landlord = curplayer = lastone = nullptr;
	basescore = questioned = 0;
	times = 1;
	for (int i = 0; i < 3; ++i){
		player[i]->NewGame();
	}
	cardheap.RandCards();
	status = GETLANDLORD;
}
//開始新遊戲
void Game::GameStart()
{
	InitGame();
	SendCard();
	scene->HideDiscardBtn();
	scene->HideQuestionBtn();
	scene->DrawBackground();
	scene->ShowScene(hMainWnd);;
	status = GETLANDLORD;
	SetTimer(hMainWnd, 1, 500, NULL);

}

void Game::LoadPlayerScore()
{
	ifstream in(szDataFile);

	if (!in)
		return;
	for (int i = 0; i < 3; ++i)
		in >> player[i]->score;
}

void Game::StorePlayerScore()
{
	ofstream out(szDataFile);

	if (!out)
		return;
	for (int i = 0; i < 3; ++i)
		out << player[i]->score << "\n";
}

//獲取當前遊戲進度狀態
Status Game::GetStatus()
{
	return status;
}
//獲取當前玩家的上家
Player *Game::ProPlayer()
{
	int i;
	for (i = 0; i < 3; ++i){
		if (player[i] == curplayer)
			break;
	}
	return player[(i + 2) % 3];
}
//獲取當前玩家的下家
Player *Game::NextPlayer()
{
	return player[NextPlayerNum()];
}
//當前玩家的下家在玩家指針數組中的下標
int Game::NextPlayerNum(void)
{
	int i;
	for (i = 0; i < 3; ++i){
		if (player[i] == curplayer)
			break;
	}
	return (i + 1) % 3;
}

bool Game::IsHumanTurn(void)
{
	return curplayer == player[0];
}

void Game::SendCard(void)
{
	while (cardheap.GetRemain() > 3){
		player[0]->AddCard(cardheap.GetCard());
		player[1]->AddCard(cardheap.GetCard());
		player[2]->AddCard(cardheap.GetCard());
	}
	for (int i = 0; i < 3; ++i)
		landlordcard[i] = cardheap.GetCard();
}
//叫地主
void Game::GetLandlord()
{
	int i = -1;
	if (!questioned){//隨機確定開始詢問的玩家
		default_random_engine e((UINT)time(nullptr));
		uniform_int_distribution<unsigned> u(0, 2);

		callbegin = i = u(e);
		status = GETLANDLORD;
	}
	else if (questioned == 3){//所有玩家都已詢問過
		if (lastone){//給出分數最高的為地主
			curplayer = landlord = lastone;
			lastone = nullptr;
		}
		else{//若均為叫牌，重新開始遊戲
			status = NOTSTART;
		}
		scene->ShowScene(hMainWnd);
		if (landlord)//地主已經確定，進入給地主發牌階段
			status = SENDLANDLORDCARD;
		SetTimer(hMainWnd, 1, 500, NULL);
		return;
	}
	if (i == -1)//不是第一次詢問，確定要詢問的下家
		i = NextPlayerNum();

	if (i == 0){//詢問到真人玩家，需要等待玩家做出選擇
		scene->ShowQuestionBtn();
		curplayer = player[0];
		return;
	}
	else{//否則直接調用玩家的AI函數
		curplayer = player[i];
		int result = curplayer->GetBaseScore(questioned, basescore);
		callscore[i] = result;
		if (result == 3){//給出三分就直接當地主
			basescore = result;
			landlord = curplayer;
			lastone = nullptr;
		}
		else if (result > basescore){//否則，給出分數大於上次給分玩家
			basescore = result;
			lastone = curplayer;//就把該玩家記錄下來
		}
		++questioned;
		scene->ShowScene(hMainWnd);;
	}
	if (landlord)//地主已確定，進入發地主牌階段
		status = SENDLANDLORDCARD;
	SetTimer(hMainWnd, 1, 500, NULL);
}
//設置真人玩家叫地主的分數
void Game::SendScore(int result)
{
	callscore[0] = result;
	if (result == 3){
		basescore = result;
		landlord = player[0];
		lastone = nullptr;
	}
	else if (result > basescore){
		basescore = result;
		lastone = player[0];
	}
	++questioned;
	scene->ShowScene(hMainWnd);
	if (landlord)
		status = SENDLANDLORDCARD;
	SetTimer(hMainWnd, 1, 500, NULL);
}
//發地主牌
void Game::SendLandlordCard()
{
	for (auto mem : landlordcard)
		landlord->AddCard(mem);
	scene->DrawBackground();//產生了地主，將地主牌正面顯示
	scene->ShowScene(hMainWnd);;
	status = DISCARD;//當前狀態為出牌階段
	SetTimer(hMainWnd, 1, 500, NULL);
}
//出牌
void Game::Discard()
{
	if (lastone == curplayer){//該玩家出牌没人壓死，新一輪出牌
		lastone = nullptr;
		for (int i = 0; i < 3; ++i){//清空出牌區
			player[i]->discard.Clear();
			player[i]->nodiscard = false;
		}

	}
	else{//清空當前出牌玩家出牌區
		curplayer->discard.Clear();
		curplayer->nodiscard = false;
	}
	scene->ShowScene(hMainWnd);

	if (curplayer == player[0]){//當前玩家為人
		if (curplayer->selection.count &&
			curplayer->HumanDiscard()){//玩家已選牌並且符合規定
			scene->HideDiscardBtn();
			lastone = curplayer;
			if (curplayer->discard.type == Bomb)//如果出牌為炸彈，增加倍率
				++times;
		}
		else{//否則繼續等待玩家選牌
			scene->ShowScene(hMainWnd);
			scene->ShowDiscardBtn();
			return;
		}

	}
	else{//當前出牌方為電腦
		curplayer->SelectCards();
		if (curplayer->Discard())
			lastone = curplayer;
		if (curplayer->discard.type == Bomb)//炸彈
			++times;
	}
	scene->ShowScene(hMainWnd);

	if (lastone->cards.empty())//最後出牌方已無手牌
		status = GAMEOVER;//遊戲結束
	else
		curplayer = NextPlayer();//下家繼續出牌

	SetTimer(hMainWnd, 1, 500, NULL);
}
//出牌提示
void Game::Hint()
{
	player[0]->selection.Clear();
	player[0]->SelectCards(true);
	if (player[0]->selection.count != 0)
		PostMessage(scene->discand, WM_MYBUTTON, TRUE, 0);
	InvalidateRect(hMainWnd, NULL, FALSE);
}
//過牌
void Game::Pass()
{
	player[0]->Pass();
	curplayer = NextPlayer();//下家出牌

	scene->ShowScene(hMainWnd);
	SetTimer(hMainWnd, 1, 500, NULL);
}

//遊戲結束
void Game::GameOver()
{
	int score = basescore * times;
	bool IsPeopleWin = false;

	curplayer = landlord;//把地主設為當前玩家，方便獲取上家和下家
	if (landlord->cards.size()){//農民勝利
		landlord->score -= score * 2;
		ProPlayer()->score += score;
		NextPlayer()->score += score;
		if (player[0] != landlord)
			IsPeopleWin = true;
	}
	else{//地主勝利
		landlord->score += score * 2;
		ProPlayer()->score -= score;
		NextPlayer()->score -= score;
		if (player[0] == landlord)
			IsPeopleWin = true;
	}

	scene->ShowScene(hMainWnd);
	if (IsPeopleWin)
		MessageBox(hMainWnd, TEXT("恭喜，您獲勝了！"), TEXT("遊戲結束"), 0);
	else
		MessageBox(hMainWnd, TEXT("很遺憾，您輸了……"), TEXT("遊戲結束"), 0);
	GameStart();
}