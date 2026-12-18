#pragma once

#include <set>
#include "cards.h"

//遊戲進度狀態
enum Status{
	NOTSTART,//遊戲未开始
	GETLANDLORD,//叫地主階段
	SENDLANDLORDCARD,//發地主牌階段
	DISCARD,//出牌階段
	GAMEOVER//遊戲結束
};
//遊戲主结構
class Game{
	friend class Player;
	friend class Scene;
public:
	Game(HWND hwnd);
	~Game();

	Status GetStatus(void);//獲取當前遊戲進度狀態
	void GameStart(void);//開始新遊戲
	void InitGame(void);//初始化相關結構
	void LoadPlayerScore();
	void StorePlayerScore();
	void RegisterScene(Scene *s){ this->scene = s; }
	inline void SendCard(void);//發牌
	void GetLandlord(void);//叫地主
	void SendScore(int result);//設置玩家叫地主分數
	void SendLandlordCard(void);//發地主牌
	Player *ProPlayer(void);//當前玩家的上家
	Player *NextPlayer(void);//當前玩家下家
	int NextPlayerNum(void);//當前玩家的下家在玩家指針數組中的下標
	bool IsHumanTurn(void);//當前玩家為player[0]
	void Discard(void);//出牌
	void Hint(void);//提示
	void Pass(void);//過牌
	void GameOver(void);//遊戲结束

private:
	Status status;//遊戲進度
	HWND hMainWnd;//主窗口
	Scene *scene;//遊戲場景
	Cards cardheap;//發牌堆
	Player *player[3];//真人玩家編號為0
	Player *landlord;//地主
	Player *curplayer;//當前出牌玩家
	Player *lastone;//最後出牌方
	int callscore[3];//各家叫地主的分數
	int callbegin;//第一個叫地主的玩家
	int basescore;//本局基本分
	int times;//本局倍率
	int questioned;//已詢問數量
	int landlordcard[3];//本局地主的專屬牌存儲區
};