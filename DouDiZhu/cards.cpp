/**************************************************************\
模塊：
	類Cards -> 鬥地主.exe
文件:
	cards.cpp
功能：
	遊戲進行需要的撲克類，用來表示一副撲克。包含洗牌及發牌函數。
作者：
	宋保明
修改歷史：
	修改人	修改時間	修改內容
	-------	-----------	-------------------------------
	宋保明	2014.12.5	創建
\**************************************************************/

#include <stdexcept>
#include <random>
#include <time.h>
#include "cards.h"

using namespace std;

Cards::Cards()
{
	for (int i = 0; i < 54; ++i)
		cards[i] = i;//初始化為0-53
	RandCards();//洗牌一次並重置牌堆剩餘牌數
	
	return;
}
//洗牌
void Cards::RandCards(void)
{
	default_random_engine e((unsigned)time(nullptr));//隨機數引擎
	uniform_int_distribution<unsigned> u(0, 53);//整型分布

	for (int i = 0; i < 54; i++){
		int rand = u(e);
		swap(cards[i], cards[rand]);
	}
	remain = 54;
	
	return;
}
//抺牌
int Cards::GetCard(void)
{
	if (!remain)
		throw runtime_error("No more card in cardset!");

	return cards[--remain];
}