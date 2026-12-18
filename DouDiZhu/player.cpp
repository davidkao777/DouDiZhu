/**************************************************************\
模塊：
	類Player -> 鬥地主.exe
文件：
	player.cpp
功能：
	用作玩家類，包含：
	1.玩家必須的結構及變量，如：手牌集、最後出牌、分數等；
	2.人工智能相關函数，如：分析手牌、將手牌按基本牌類型拆分及組合、
	  判斷叫地主分數、應當出什麼牌的判斷等。
作者：
	宋保明
修改歷史：
	修改人	修改時間	修改内容
	-------	-----------	-------------------------------
	宋保明	2014.12.5	創建
\**************************************************************/

#include <Windows.h>
#include <algorithm>
#include <vector>
#include <map>
#include <set>
#include "cardgroup.h"
#include "game.h"
#include "player.h"

using namespace std;

Player::Player(Game &game)
: game(game)
, test(false)
, nodiscard(false)
, score(1000)
{

}
//開始新的一局，做一些初始化集合等的操作
void Player::NewGame()
{
	test = false;
	nodiscard = false;
	cards.clear();
	ClearAnalyse();
	selection.Clear();
	discard.Clear();
}
//清空分析牌集合
void Player::ClearAnalyse()
{
	if (analyse.empty())
		return;

	for (auto mem : analyse)
		delete mem;
	analyse.clear();

	return;
}
//回調函數
bool Player::MyCompare(CardGroup *c1, CardGroup *c2)
{
	if (c1->type != c2->type)
		return c1->type < c2->type;
	else
		return c1->value < c2->value;
}

//本局是否想當地主，並给出基本分
//叫牌原則参考：http://hi.baidu.com/lvhxwhcuygafpyr/item/1cf4b335205f78627c034ba9
//因為在鬥地主中，火箭、炸彈、王和2可以認為是大牌，所以叫牌需要按照這些牌的多少來判斷。下面是一個簡單的原則：
//假定火箭為8分，炸彈为6分，大王4分，小王3分，一個2為2分，則當分數
//大於等於7分時叫三倍；
//大於等於5分時叫二倍；
//大於等於3分時叫一倍；
//小於三分不叫。
int Player::GetBaseScore(int questioned, int nowscore)
{
	if (questioned == 2 && nowscore == 0)//如果前兩位都未叫牌，直接3分當地主，你懂得~
		return 3;

	int sum = 0;
	map<int, int> needanalyse;//方便分析的權值-數量集合
	for (auto mem : cards)
		++needanalyse[CardGroup::Translate(mem)];//根據手牌構造待分析集合

	if (needanalyse.find(16) != needanalyse.end() &&
		needanalyse.find(17) != needanalyse.end())//存在王炸
		sum += 8;
	else if (needanalyse.find(16) != needanalyse.end())//一張小王
		sum += 3;
	else if (needanalyse.find(17) != needanalyse.end())//一張大王
		sum += 4;

	if (needanalyse.find(15) != needanalyse.end())//2的數量
		sum += 2 * needanalyse[15];

	for (auto mem : needanalyse){
		if (mem.second == 4)//炸彈
			sum += 6;
	}
	int result;
	if (sum >= 7)
		result = 3;
	else if (sum >= 5 && sum < 7)
		result = 2;
	else if (sum >= 3 && sum < 5)
		result = 1;
	else
		result = 0;
	return (result > nowscore ? result : 0);
}
//分析選牌是否符合規定
bool Player::IsValid()
{
	if (game.lastone && game.lastone->discard.count != selection.count &&
		selection.count != 4 && selection.count != 2)//跟牌，但數量不符且不可能為炸彈
		return false;

	selection.type = Unkown;
	AnalyseSelection();//分析所選牌的類型及權值

	if (selection.type == Unkown)//所選牌不符合規定
		return false;

	if (game.lastone){
		if (selection.type == Bomb &&
			(game.lastone->discard.type != Bomb ||
			selection.value > game.lastone->discard.value))
			return true;
		if (selection.type != game.lastone->discard.type ||
			selection.count != game.lastone->discard.count)//類型不符或數量不符
			return false;
		if (selection.value <= game.lastone->discard.value)//選牌不大於上家牌
			return false;
	}
	return true;
}
//對選牌進行分析
void Player::AnalyseSelection()
{
	int NumMax = 0,//同牌面的最大數量
		ValueMax = 0;//最大數量的最大權值

	//判斷是否為王炸
	if (selection.count == 2 &&
		selection.group.find(16) != selection.group.end() &&
		selection.group.find(17) != selection.group.end()){
		selection.type = Bomb;
		selection.value = 17;
		return;
	}
	//找出相同牌面的最大數量，和最大權值
	for (auto mem : selection.group){
		if (mem.second >= NumMax && mem.first > ValueMax){
			NumMax = mem.second;
			ValueMax = mem.first;
		}
	}
	//根據牌面相同的最大數量判斷類型
	switch (NumMax){
	case 4:
		if (selection.count == 4){//炸彈
			selection.type = Bomb;
			selection.value = ValueMax;
			return;
		}
		if (selection.count == 6){//四帶兩張
			selection.type = FourSeq;
			selection.value = ValueMax;
			return;
		}
		if (selection.count == 8){//四带兩對
			for (auto mem : selection.group){
				if (mem.second != 2 && mem.second != 4)//牌面不合規
					return;
			}
			selection.type = FourSeq;
			selection.value = ValueMax;
			return;
		}
		return;//牌面不合規
	case 3:
	{
			  if (selection.count == 3){//三條
				  selection.type = Three;
				  selection.value = ValueMax;
				  return;
			  }
			  if (selection.count == 4){//三帶一張
				  selection.type = ThreePlus;
				  selection.value = ValueMax;
				  return;
			  }
			  if (selection.count == 5){//三帶兩張
				  for (auto mem : selection.group){
					  if (mem.second != 3 && mem.second != 2)
						  return;
				  }
				  selection.type = ThreePlus;
				  selection.value = ValueMax;
				  return;
			  }
			  int begin = 0, n = 0;
			  for (auto mem : selection.group){//判断连续的3张牌面的最大数量
				  if (mem.second == 3){
					  if (!begin || begin == mem.first)
						  ++n;
					  if (!begin)
						  begin = mem.first;
					  if (begin != mem.first && n == 1){
						  n = 1;
						  begin = mem.first;
					  }
					  ++begin;
				  }
			  }
			  if (selection.count == 3 * n){//三順
				  selection.type = ThreeSeq;
				  selection.value = ValueMax;
				  return;
			  }
			  if (selection.count == 4 * n){//飛機帶單張的翅膀
				  selection.type = Airplane;
				  selection.value = ValueMax;
				  return;
			  }
			  if (selection.count == 5 * n){//飛機帶對子的翅膀
				  for (auto mem : selection.group){
					  if (mem.second != 2 && mem.second != 3)//
						  return;
				  }
				  selection.type = Airplane;
				  selection.value = ValueMax;
				  return;
			  }
			  return;//牌不合規
	}
	case 2:
		if (selection.count == 2){//一對
			selection.type = Double;
			selection.value = ValueMax;
			return;
		}
		if (selection.count >= 6 && !(selection.count % 2)){//連對
			int begin = 0;
			for (auto mem : selection.group){//確定牌是連續的，並且都是成對的
				if (!begin)
					begin = mem.first;
				if (begin++ != mem.first || mem.second != 2)//牌不符合規定
					return;
			}
			selection.type = DoubleSeq;
			selection.value = ValueMax;
			return;
		}
		return;//牌不符合規定
	case 1:
		if (selection.count == 1){//單張
			selection.type = Single;
			selection.value = ValueMax;
			return;
		}
		else if (selection.count >= 5){//判斷是否為順子
			int begin = 0;
			for (auto mem : selection.group){
				if (!begin)
					begin = mem.first;
				if (begin++ != mem.first || mem.first >= 15)//牌不是連續的或者帶了2及以上的牌
					return;
			}
			selection.type = SingleSeq;//單順
			selection.value = ValueMax;
			return;
		}
	default://下落，不符合規定
		return;
	}

}

//給定權值，從集合中查找相應0-53數字，然後從集合中删除並返回該數字；不存在或無效返回-1
int Player::ValueToNum(set<int> &cardscopy, int value)
{
	if (value<3 || value>17 || cardscopy.empty())
		return -1;
	//	throw runtime_error("Value not in set!");

	if (value == 16 && cardscopy.find(52) != cardscopy.end()){
		cardscopy.erase(52);
		return 52;
	}
	else if (value == 17 && cardscopy.find(53) != cardscopy.end()){
		cardscopy.erase(53);
		return 53;
	}
	else{
		for (int i = (value - 3) * 4, j = 0; j < 4; ++j){
			if (cardscopy.find(i + j) != cardscopy.end()){
				cardscopy.erase(i + j);
				return i + j;
			}

		}
		return -1;
		//throw runtime_error("Value not in set!");
	}
}

//删除分析堆中數量為零的元素
void Player::FreshenMap(map<int, int> &m)
{
	bool notcomplete = true;
	while (notcomplete){
		notcomplete = false;
		auto b = m.begin();
		for (; b != m.end(); ++b){
			if (b->second == 0){
				m.erase(b);
				notcomplete = true;
				break;
			}
		}
	}
}

//拆分手牌牌型並組成基本牌集合
void Player::DivideIntoGroups(void)
{
	if (analyse.size())//牌型集合非空，返回
		return;

	set<int> cardscopy(cards);//手牌副本
	map<int, int> needanalyse;//方便分析的權值-數量集合

	for (auto mem : cardscopy)
		++needanalyse[CardGroup::Translate(mem)];//根據手牌構造待分析集合

	if (needanalyse.find(16) != needanalyse.end() &&
		needanalyse.find(17) != needanalyse.end()){//滿足條件存在王炸
		CardGroup *c = new CardGroup(Bomb, 17);
		for (int i = 16; i < 18; ++i){
			c->AddNumber(ValueToNum(cardscopy, i));
			needanalyse.erase(i);
		}
		analyse.push_back(c);
	}

	for (auto mem : needanalyse){
		if (mem.second == 4){	//炸彈
			CardGroup *c = new CardGroup(Bomb, mem.first);
			for (int i = 0; i < 4; ++i){
				c->AddNumber(ValueToNum(cardscopy, mem.first));
			}
			analyse.push_back(c);
			needanalyse[mem.first] = 0;
		}
	}
	//删除分析堆中數量為零的元素
	FreshenMap(needanalyse);

	//提前處理2
	if (needanalyse.find(15) != needanalyse.end()){
		CardGroup *c = new CardGroup(Unkown, 15);
		int n = needanalyse[15];
		switch (n){
		case 3:
			c->type = Three;
			break;
		case 2:
			c->type = Double;
			break;
		case 1:
			c->type = Single;
			break;
		}
		for (int i = 0; i < n; ++i)
			c->AddNumber(ValueToNum(cardscopy, 15));
		needanalyse.erase(15);
		analyse.push_back(c);
	}
	//查找單順
	int begin, n;
	bool exist = true;
	while (exist && needanalyse.size()){
		begin = n = 0;
		for (auto b = needanalyse.begin(); b != needanalyse.end(); ++b){
			if (b->second > 0){//跳過為零的元素
				if (!begin)
					begin = b->first;
				if (begin == b->first)
					++n;
				++begin;
			}
			if (n == 5){//滿足組成單順的數量
				auto p = b;
				int first = p->first - 4;//單順的第一個
				CardGroup *c = new CardGroup(SingleSeq, p->first);
				for (first; first <= p->first; ++first){
					c->AddNumber(ValueToNum(cardscopy, first));
					--needanalyse[first];//減一
				}
				analyse.push_back(c);
				exist = true;
				break;//從開始重新查找
			}
			//连续牌面數量小於五個，重新計數；或者已到集合最後數量仍不滿足
			auto end = needanalyse.end();
			if (begin - 1 != b->first || b == --end){
				if (b->second > 0){
					begin = b->first;
					++begin;
					n = 1;
				}
				else
					begin = n = 0;
				exist = false;
			}

		}
	}

	//删除分析堆中數量為零的元素
	FreshenMap(needanalyse);
	//如可能，繼續往單順中添加剩餘牌
	for (auto mem : analyse){
		if (mem->type == SingleSeq){//針對每個單順
			for (auto m : needanalyse){
				if (m.second > 0 && m.first == mem->value + 1){//剩餘牌中還有比單順最大大一的牌
					mem->AddNumber(ValueToNum(cardscopy, m.first));
					++mem->value;
					--needanalyse[m.first];

				}
			}
		}
	}
	//删除分析堆中數量為零的元素
	FreshenMap(needanalyse);

	//如現有單順中有可以對接成更長的單順；或兩個單順元素相同，組合成双順
	for (auto mem1 : analyse){
		if (mem1->type == SingleSeq){//單順1
			for (auto mem2 : analyse){
				if (mem2->type == SingleSeq && mem1 != mem2){//單順2，且和單順1不是同一個
					if (mem1->value < mem2->value){//mem1在前
						if (mem1->value == mem2->value - mem2->count){//可以拼接
							for (auto m : mem2->cards)
								mem1->AddNumber(m);
							mem1->value = mem2->value;
							mem2->type = Unkown;
						}
					}
					else if (mem1->value > mem2->value){//mem1在後
						if (mem2->value == mem1->value - mem1->count){
							for (auto m : mem1->cards)
								mem2->AddNumber(m);
							mem2->value = mem1->value;
							mem1->type = Unkown;
						}
					}
					else{//測試是否完全一樣，可以合併成双順
						if (mem1->count == mem2->count){
							for (auto m : mem2->cards)
								mem1->AddNumber(m);
							mem1->type = DoubleSeq;
							mem2->type = Unkown;
						}
					}
				}
			}
		}
	}
	if (needanalyse.empty()){//分析集合已空，返回
		DeleteUnkown();
		sort(analyse.begin(), analyse.end(), MyCompare);
		return;
	}

	//双順，只查找數量大於等於2的連續牌，並且3個以上相連
	begin = n = 0;
	auto last = --needanalyse.end();
	for (auto b = needanalyse.begin(); b != needanalyse.end(); ++b){
		if (b->second >= 2){
			if (!begin)
				begin = b->first;
			if (begin == b->first)
				++n;
			++begin;
		}
		if (begin && begin - 1 != b->first || b == last){//出现與之前不連續的,或已到集合最後
			if (n >= 3){
				auto p = b;
				if (begin - 1 != b->first)
					--p;
				CardGroup *c = new CardGroup(DoubleSeq, p->first);
				for (int i = n; i > 0; --i, --p){
					for (int j = 0; j < 2; ++j){
						c->AddNumber(ValueToNum(cardscopy, p->first));
						--p->second;
					}
				}
				analyse.push_back(c);
			}
			if (b->second >= 2){
				n = 1;//當前分析牌是兩張以上的
				begin = b->first;
				++begin;
			}
			else{
				n = 0;
				begin = 0;
			}
		}
	}

	//删除分析堆中數量為零的元素
	FreshenMap(needanalyse);

	//三順
	//查找是否有重合的單順和双順组合成三順
	for (auto mem1 : analyse){
		if (mem1->type == SingleSeq){
			for (auto mem2 : analyse){
				if (mem2->type == DoubleSeq){
					if (mem1->value == mem2->value && mem1->count * 2 == mem2->count){
						for (auto m : mem1->cards)
							mem2->AddNumber(m);
						mem2->type = ThreeSeq;
						mem1->type = Unkown;
					}
				}
			}
		}
	}

	if (needanalyse.empty()){
		DeleteUnkown();
		sort(analyse.begin(), analyse.end(), MyCompare);
		return;
	}
	//剩餘牌中查找三順
	begin = n = 0;
	last = --needanalyse.end();
	for (auto b = needanalyse.begin(); b != needanalyse.end(); ++b){
		if (b->second == 3){
			if (!begin)
				begin = b->first;
			if (begin == b->first)
				++n;
			++begin;
		}
		if (begin && begin - 1 != b->first || b == last){//出现與之前不連續的,或已到集合最後
			if (n >= 2){//存在2組及以上
				auto p = b;
				if (begin - 1 != b->first)
					--p;
				CardGroup *c = new CardGroup(ThreeSeq, p->first);
				for (int i = n; i > 0; --i, --p){
					for (int j = 0; j < 3; ++j){
						c->AddNumber(ValueToNum(cardscopy, p->first));
						--p->second;
					}
				}
				analyse.push_back(c);
				if (b->second == 3){//當前分析牌為3張，
					n = 1;
					begin = b->first;
					++begin;
				}
				else{
					n = 0;
					begin = 0;
				}
			}
		}
	}
	//三條
	for (auto mem : needanalyse){
		if (mem.second == 3){
			CardGroup *c = new CardGroup(Three, mem.first);
			for (int i = 0; i < 3; ++i)
				c->AddNumber(ValueToNum(cardscopy, mem.first));
			needanalyse[mem.first] = 0;
			analyse.push_back(c);
		}
	}

	//對子
	for (auto mem : needanalyse){
		if (mem.second == 2){
			CardGroup *c = new CardGroup(Double, mem.first);
			for (int i = 0; i < 2; ++i)
				c->AddNumber(ValueToNum(cardscopy, mem.first));
			needanalyse[mem.first] = 0;
			analyse.push_back(c);
		}
	}
	//删除分析堆中數量為零的元素
	FreshenMap(needanalyse);

	//單牌
	for (auto mem : needanalyse){
		if (mem.second != 1)
			break;
		//	throw runtime_error("Still has singleness card");
		CardGroup *c = new CardGroup(Single, mem.first);
		c->AddNumber(ValueToNum(cardscopy, mem.first));
		needanalyse[mem.first] = 0;
		analyse.push_back(c);
	}
	//删除分析堆中數量為零的元素
	FreshenMap(needanalyse);

	DeleteUnkown();
	sort(analyse.begin(), analyse.end(), MyCompare);

}

//由三條、三順完善成三帶一和飛機；先找單牌，再找對子，均不夠就保持原樣
void Player::ThreeplusAndAirplane()
{
	int n,
		doublecount = 0,//統計對子的数量，方便下面的整合
		singlecount = 0;//統計單張数量

	for (auto mem : analyse){
		if (mem->type == Single)
			++singlecount;
		else if (mem->type == Double)
			++doublecount;
	}

	for (auto mem : analyse){//完善飛機
		if (mem->type == ThreeSeq){
			n = mem->count / 3;
			if (singlecount >= n){
				for (auto temp : analyse){
					if (temp->type == Single){
						for (auto m : temp->cards)
							mem->AddNumber(m);
						temp->type = Unkown;
						--singlecount;
						--n;
					}
					if (!n){
						mem->type = Airplane;
						break;
					}
				}
			}
			else if (doublecount >= n){
				for (auto temp : analyse){
					if (temp->type == Double){
						for (auto m : temp->cards)
							mem->AddNumber(m);
						temp->type = Unkown;
						--doublecount;
						--n;
					}
					if (!n){
						mem->type = Airplane;
						break;
					}
				}
			}
		}
	}
	for (auto mem : analyse){//完善三帶一
		if (mem->type == Three){
			if (singlecount){
				for (auto temp : analyse){
					if (temp->type == Single){
						for (auto m : temp->cards)
							mem->AddNumber(m);
						temp->type = Unkown;
						--singlecount;
						mem->type = ThreePlus;
						break;
					}
				}
			}
			else if (doublecount){
				for (auto temp : analyse){
					if (temp->type == Double){
						for (auto m : temp->cards)
							mem->AddNumber(m);
						temp->type = Unkown;
						--doublecount;
						mem->type = ThreePlus;
						break;
					}
				}
			}
		}
	}
}

//删除所有未知類型的牌型
void Player::DeleteUnkown(void)
{
	auto b = analyse.begin();
	while (b != analyse.end()){
		if ((*b)->type == Unkown){
			delete *b;
			b = analyse.erase(b);
		}
		else
			++b;
	}
}

//電腦選牌
void Player::SelectCards(bool hint)
{
	if (analyse.empty())//是否需要重新分析手牌
		DivideIntoGroups();
	ThreeplusAndAirplane();
	DeleteUnkown();
	sort(analyse.begin(), analyse.end(), MyCompare);

	if (analyse.size() == 2){//手数為2，且有適合的炸彈直接出
		for (auto mem : analyse){
			if (mem->type == Bomb){
				if (game.lastone != nullptr &&//如果自己是接别人的牌
					game.lastone->discard.type == Bomb &&//别人最後出牌為炸彈，
					mem->value <= game.lastone->discard.value)//且自己的炸彈不大於對方時，
					continue;//不能選擇改牌
				selection = *mem;
				return;
			}
		}
	}
	
	if (game.lastone == nullptr)
		Myself();//直接出牌
	else if (!hint && this != game.landlord && game.lastone != game.landlord)
		Friend();//跟友方牌：最後出牌的是友方,並且不是提示
	else
		Enemy(hint);//跟敵方的牌或提示
}

void Player::Myself()
{
	if (analyse.size() == 1){//剩最後一手牌
		selection = *analyse[0];
		return;
	}

	if (analyse.size() == 2){//剩兩手牌，出最大的那組
		//“查看”其它玩家手牌，只為分析剩餘牌中的最大的
		int maxNum = 0;
		Player *p = game.ProPlayer();
		if (*p->cards.rbegin() > maxNum)
			maxNum = *p->cards.rbegin();
		p = game.NextPlayer();
		if (*p->cards.rbegin() > maxNum)
			maxNum = *p->cards.rbegin();
		for (auto mem : analyse){//如果手中有比剩餘牌還大的一手牌，就先打出該牌
			if (mem->value > CardGroup::Translate(maxNum)){
				selection = *mem;
				return;
			}
		}
		//否則，打出牌類型最大的牌
		selection = *analyse[1];
		return;
	}
	if (game.NextPlayer()->cards.size() == 1){//下家手牌數為1
		if (this != game.landlord && game.lastone != game.landlord){//下家為友方
			//没試驗過下家牌，就打出最小的一張；否則就正常出牌
			if (!test){
				if (analyse[0]->type == Single &&
					analyse[0]->value == CardGroup::Translate(*(cards.begin()))){
					selection = *analyse[0];
					return;
				}
				else{
					selection.AddNumber(*(cards.begin()));
					selection.type = Single;
					selection.value = selection.group.begin()->first;
					//拆牌了！要重新分析牌
					ClearAnalyse();
					return;
				}

			}

		}
		else{//下家為敵方剩1牌
			//待實現！！
			//思路是盡量不出單牌，只有單牌了的話就從大到小出
		}
	}
	//正常順序出牌：(A以上的牌盡量不直接出、炸彈不直接出)
	//單牌→對子→双順→單順→三條、三帶一、飛機
	for (auto mem : analyse){
		if ((mem->type == Single || mem->type == Double) &&
			mem->value >= 15 || mem->type == Bomb)
			continue;
		selection = *mem;
		return;
	}
	selection = *analyse[0];
	return;
}

void Player::Friend()
{
	if (game.lastone != game.landlord && game.ProPlayer() == game.landlord){
		return;//上家為地主，但最後出牌方為友方，則不出牌
	}
	for (auto mem : analyse){//查找相應牌
		if (mem->type == game.lastone->discard.type &&
			mem->count == game.lastone->discard.count &&
			mem->value > game.lastone->discard.value){

			selection = *mem;
			break;
		}
	}
	if (analyse.size() > 2 && selection.value > 14)
		selection.Clear();//手牌手數大於2，並且所選牌權值大於14（A），則不出牌
	return;
}

void Player::Enemy(bool hint)
{
	auto lastdiscard = game.lastone->discard;//敵方出牌

	//拆成基本牌
	ClearAnalyse();
	DivideIntoGroups();
	sort(analyse.begin(), analyse.end(), MyCompare);

	for (auto mem : analyse){//查看是否有相應牌，並且權值大
		if (mem->type == lastdiscard.type &&
			mem->count == lastdiscard.count &&
			mem->value > lastdiscard.value){

			selection = *mem;
			return;
		}
	}
	//需要拆牌
	switch (lastdiscard.type){
	case Single://敵方出的是單牌
		NeedSigle();
		break;
	case Double:
		NeedDouble();
		break;
	case SingleSeq:
		NeedSigleSeq();
		break;
	case Three:
		break;
	case ThreePlus://三帶一
		NeedThreePlus();
		break;
	case Airplane://飛機，需要組合
		NeedAirplane();
		break;
	default:
		break;
	}
	if (selection.count)
		return;
	//敵方剩一張牌，或有適合的炸彈，就出炸彈
	if (hint || lastdiscard.count > 3 || lastdiscard.value > 14){
		for (auto mem : analyse){
			if (mem->type == Bomb){
				if (game.lastone->discard.type == Bomb &&//如果别人最後出牌為炸彈，
					mem->value <= game.lastone->discard.value)//且自己的炸彈不大於對方時，
					continue;//不能選擇改牌
				selection = *mem;
				return;
			}
		}
	}
	return;
}

void Player::NeedSigle()
{
	auto lastdiscard = game.lastone->discard;//敵方出牌

	for (auto mem : analyse){
		if (mem->type == SingleSeq && mem->count > 5){//首先,拆單順數量大於5的
			if (mem->group.begin()->first > lastdiscard.value){
				selection.AddNumber(*mem->cards.begin());
				selection.value = mem->group.begin()->first;
				selection.type = Single;
				ClearAnalyse();//拆牌了，一定要清空
				return;
			}
			else if (mem->group.rbegin()->first > lastdiscard.value){
				selection.AddNumber(*(mem->cards.rbegin()));
				selection.value = mem->value;
				selection.type = Single;
				ClearAnalyse();//拆牌了，一定要清空
				return;
			}
		}
	}
	for (auto mem : analyse){
		if (mem->type == Three){//其次,拆三條
			if (mem->group.begin()->first > lastdiscard.value){
				selection.AddNumber(*mem->cards.begin());
				selection.value = mem->group.begin()->first;
				selection.type = Single;
				ClearAnalyse();//拆牌了，一定要清空
				return;
			}
		}
	}
	for (auto mem : analyse){
		if (mem->type == Double){//再者,拆對子
			if (mem->group.begin()->first > lastdiscard.value){
				selection.AddNumber(*mem->cards.begin());
				selection.value = mem->group.begin()->first;
				selection.type = Single;
				ClearAnalyse();//拆牌了，一定要清空
				return;
			}
		}
	}
}

void Player::NeedDouble()
{
	auto lastdiscard = game.lastone->discard;//敵方出牌

	for (auto mem : analyse){
		if (mem->type == Three){//拆三條
			if (mem->group.begin()->first > lastdiscard.value){
				auto b = mem->cards.begin();
				for (int i = 0; i < 2; ++i)
					selection.AddNumber(*b++);
				selection.value = mem->group.begin()->first;
				selection.type = Double;
				ClearAnalyse();//拆牌了，一定要清空
				return;
			}
		}
	}
	for (auto mem : analyse){
		int i = 0, m = 0;
		if (mem->type == ThreeSeq){//拆三順
			if (mem->group.begin()->first > lastdiscard.value){
				auto b = mem->cards.begin();
				for (int i = 0; i < 2; ++i)
					selection.AddNumber(*b++);
				selection.value = mem->group.begin()->first;
				selection.type = Double;
				ClearAnalyse();//拆牌了，一定要清空
				return;
			}
			else if (mem->group.rbegin()->first > lastdiscard.value){
				selection.AddNumber(*(mem->cards.rbegin()));
				selection.value = mem->value;
				selection.type = Double;
				ClearAnalyse();//拆牌了，一定要清空
				return;
			}
		}
	}
}

void Player::NeedSigleSeq()
{
	auto lastdiscard = game.lastone->discard;//敵方出牌

	for (auto mem : analyse){
		if (mem->type == SingleSeq &&
			mem->value > lastdiscard.value &&
			mem->count > lastdiscard.count){//拆更長的單順
			if (mem->count - (mem->value - lastdiscard.value) >= lastdiscard.count){
				//長單順是從短單順的開始的元素或更小的元素開始的
				for (int i = lastdiscard.value - lastdiscard.count + 2, j = 0;
					j < lastdiscard.count; ++j)
					selection.AddNumber(ValueToNum(mem->cards, i + j));
				selection.value = lastdiscard.value + 1;
				selection.type = SingleSeq;
				ClearAnalyse();//拆牌了，一定要清空
				return;
			}
			else{//長單順的開始元素比短單順的開始元素大
				int i = 0;
				auto b = mem->cards.begin();
				for (; i < lastdiscard.count; ++i, ++b)
					selection.AddNumber(*b);
				selection.value = CardGroup::Translate(*--b);
				selection.type = SingleSeq;
				ClearAnalyse();//拆牌了，一定要清空
				return;
			}
		}
	}
}

void Player::NeedThreePlus()
{
	auto b = analyse.begin();
	for (; b != analyse.end(); ++b){//查找比對方三張相同牌的牌面大的三條
		if ((*b)->type == Three && (*b)->value > game.lastone->discard.value){
			break;
		}
	}
	if (b == analyse.end())//如果没有
		return;//跳出
	if (game.lastone->discard.count == 4){//最後出牌為三帶一張
		if (analyse[0]->type == Single){//有單牌
			for (auto m : analyse[0]->cards)
				(*b)->AddNumber(m);
			(*b)->type = ThreePlus;
			analyse[0]->type = Unkown;
			selection = **b;
			return;
		}
		else{//需要拆牌
			for (auto mem : analyse){
				if (mem->type == SingleSeq && mem->count > 5){//首先,拆單順數量大於5的
					selection = **b;
					selection.AddNumber(*mem->cards.begin());
					selection.type = ThreePlus;
					ClearAnalyse();//拆牌了，一定要清空
					return;
				}
			}
			for (auto mem : analyse){
				if (mem->type == Three && mem != *b && mem->value < 14){//其次,拆三條
					selection = **b;
					selection.AddNumber(*mem->cards.begin());
					selection.type = ThreePlus;
					ClearAnalyse();//拆牌了，一定要清空
					return;
				}
			}
			for (auto mem : analyse){
				if (mem->type == Double && mem->value < 14){//再者,拆對子
					selection = **b;
					selection.AddNumber(*mem->cards.begin());
					selection.type = ThreePlus;
					ClearAnalyse();//拆牌了，一定要清空
					return;
				}
			}
		}
	}
	else{//三帶一對
		for (auto mem : analyse){//先找對子
			if (mem->type == Double && mem->value < 14){
				for (auto m : mem->cards)
					(*b)->AddNumber(m);
				(*b)->type = ThreePlus;
				mem->type = Unkown;
				selection = **b;
				return;
			}
		}
		for (auto mem : analyse){
			if (mem->type == Three && mem != *b && mem->value < 14){//其次,拆三條
				selection = **b;
				for (int i = 0; i < 3; ++i)
					selection.AddNumber(*mem->cards.begin());
				selection.type = ThreePlus;
				ClearAnalyse();//拆牌了，一定要清空
				return;
			}
		}
	}
}

void Player::NeedAirplane()
{
	ClearAnalyse();
	DivideIntoGroups();
	sort(analyse.begin(), analyse.end(), MyCompare);

	int wing = 0,//翅膀類型
		n = 0;//單順中三張牌的個數
	for (auto mem : game.lastone->discard.group){
		if (mem.second == 3)
			++n;
	}
	if (game.lastone->discard.count == 5 * n)//飛機翅膀為對子
		wing = 2;
	else{//飛機翅膀為單張
		while (game.lastone->discard.count != 4 * n)
			--n;
		wing = 1;
	}
	auto b = analyse.begin();
	for (; b != analyse.end(); ++b){
		if ((*b)->type == ThreeSeq &&
			(*b)->count == 3 * n &&
			(*b)->value > game.lastone->discard.value)
			break;
	}
	if (b == analyse.end())
		return;
	int count = 0;
	for (auto mem : analyse){
		if (mem->type == (wing == 1 ? Single : Double))
			++count;
	}
	if (count < n)
		return;
	for (auto mem : analyse){
		if (mem->type == (wing == 1 ? Single : Double)){
			for (auto m : mem->cards)
				(*b)->AddNumber(m);
			mem->type = Unkown;
			--n;
		}
		if (!n)
			break;
	}
	(*b)->type = Airplane;
	selection = **b;
	return;
}

//出牌並重置分析集合
bool Player::DiscardAndClear()
{
	discard = selection;//把選牌放入出牌區：打出選牌
	bool needclear = true;//本次出牌是否為拆牌，需要更新分析牌堆
	for (auto b = analyse.begin(); b != analyse.end(); ++b){
		if ((*b)->type == selection.type &&
			(*b)->value == selection.value &&
			(*b)->count == selection.count){//不是拆牌
			delete (*b);
			analyse.erase(b);
			needclear = false;//不需要清空
			break;
		}
	}
	if (needclear)//需要清空，下次出牌要重新分析
		ClearAnalyse();

	for (auto mem : selection.cards){
		cards.erase(mem);//從手牌中删除打出牌
	}
	selection.Clear();//清空選牌區
	return true;
}
//電腦出牌
bool Player::Discard(void)
{
	if (selection.count == 0){//電腦選牌區為空，說明不出
		nodiscard = true;
		return false;
	}
	//否則正常打出
	return DiscardAndClear();
}
//玩家出牌
bool Player::HumanDiscard()
{
	if (!IsValid()){//選牌不符合規定
		selection.Clear();//清空選牌
		return false;//不允許出
	}
	//否則正常打出，並分析是否拆牌
	return DiscardAndClear();
}
//過牌
void Player::Pass(void)
{
	nodiscard = true;
	selection.Clear();
	return;
}