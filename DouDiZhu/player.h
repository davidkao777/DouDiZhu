#pragma once

//玩家類
class Player{
	friend class Game;
	friend class Scene;
public:
	Player(Game &game);

	void NewGame(void);//開始新的一局，做一些初始化集合等的操作
	void ClearAnalyse(void);//清空分析牌集合
	int GetBaseScore(int questioned,int nowscore);//本局是否想當地主，並給出基本分
	void AddCard(int num){ cards.insert(num); }//抹牌
	int GetRemain(void){ return cards.size(); }//剩餘牌數
	bool IsValid(void);//判斷選擇牌是否合格
	void AnalyseSelection(void);//分析選擇牌類型及總權值
	void DivideIntoGroups(void); //分析並拆分牌型
	void ThreeplusAndAirplane(void);//从分析後的基本牌型中組合三帶一和飛機
	void DeleteUnkown(void);//删除牌型集合中未知類型
	void SelectCards(bool hint=false);//選牌
	void Myself();//直接出牌
	void Friend();//跟友方牌
	void Enemy(bool hint);//跟敵方牌
	void NeedSigle();//拆出單張
	void NeedDouble();
	void NeedSigleSeq();
	void NeedThreePlus();
	void NeedAirplane();
	bool Discard(void); //AI出牌
	bool HumanDiscard();//玩家出牌
	bool DiscardAndClear();//出牌並重置相應結構
	//void Hint(void); //提示牌
	void Pass(void);//過牌，重置相應結構
	//給定權值，從集合中查找相應0-53數字，然後從集合中删除並返回該數字；不存在或無效返回-15
	int ValueToNum(std::set<int> &cardscopy, int value);
	void FreshenMap(std::map<int, int> &m);//删除分析堆中數量為零的元素
	static bool MyCompare(CardGroup *c1, CardGroup *c2);//對分析後牌集合排序的回調函數

private:
	Game &game;//遊戲對象
	bool test;//是否試過送下家走
	bool nodiscard;//不出標誌
	int score;//玩家當前分數
	std::set<int> cards;//手牌
	std::vector<CardGroup*> analyse;//分析後拆分的牌型集合
	CardGroup selection;//選擇牌的集合
	CardGroup discard;//打出的牌的集合
};