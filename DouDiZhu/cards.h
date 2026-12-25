#pragma once

//發牌堆類
class Cards{
public:
	Cards();
	void RandCards(void);//洗牌
	int GetCard();//抹牌
	int GetRemain(void){ return remain; };

private:
	int cards[54];//牌數組
	int remain;//剩餘牌數
};