#pragma once



//一組牌的可能頪型
enum Type{
	Unkown,//未知
	Single,//單張
	Double,//對子
	Three,//三條
	SingleSeq,//單順
	DoubleSeq,//雙順
	ThreeSeq,//三順
	ThreePlus,//三帶一（一張或一對）
	Airplane,//飛機
	FourSeq,//四帶二（兩張或兩對）
	Bomb,//炸彈、王炸
};
//牌型結構
class CardGroup{
	friend class Player;
	friend class Game;
	friend class Scene;
public:
	CardGroup();
	CardGroup(Type t, int v);
	CardGroup& operator=(CardGroup &cg);
	void AddNumber(int num);//添加0-53表示的牌元素
	void DeleteNumber(int num);//去掉一張牌
	void Clear(void);//重置此結構
	//把0-53轉換成3-17權值，其中A（14）、2（15）、小王（16）、大王（17）
	static int Translate(int num);
private:
	std::map<int, int> group;//3-17權值集合
	std::set<int> cards;//0-53組成的集合，主要用於方便畫面顯示
	Type type;//牌型類型（單牌、對子等等）
	int value;//權值
	int count;//此結構元素數量（牌數量）
};