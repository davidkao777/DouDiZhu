/**************************************************************\
模塊：
	類Scene -> 鬥地主.exe
文件：
	scene.cpp
功能：
	繪製及顯示遊戲畫面，並參與遊戲介面與用戶交互，比如
	用戶在遊戲介面點擊之後，由該部份進行判斷是否點擊相應牌，
	並對改牌進行選擇，然後再反映到遊戲畫面進行相應操作
作者：
	宋保明
修改歷史：
	修改人	修改時間	修改内容
	-------	-----------	-------------------------------
	宋保明	2014.12.9	創建
\**************************************************************/

#include <Windows.h>
#include <vector>
#include <map>
#include <set>
#include "winmain.h"
#include "cardgroup.h"
#include "player.h"
#include "game.h"
#include "scene.h"

Scene::Scene(Game *g)
: game(g)
{
	sceneSize.cx = 850;
	sceneSize.cy = 540;
	cardSize.cx = 71;
	cardSize.cy = 96;
	game->RegisterScene(this);
}

Scene::~Scene()
{
	DeleteDC(hdcScene);
	DeleteDC(hdcBkg);
	DeleteDC(hdcHumanCards);
	DeleteDC(hdcCardBack);
	DeleteDC(hdcCards);
	DeleteObject(hbmBkg);
	DeleteObject(hbmCardBack);
	DeleteObject(hbmCards);
	DeleteObject(hbmScene);
	DeleteObject(hbmHumanCards);
	DeleteObject(hbrush);
}
//返回遊戲場景尺寸
SIZE Scene::GetSize()
{
	return sceneSize;
}
//初始化遊戲場景
void Scene::InitScene(HWND hwnd)
{
	int x = sceneSize.cx / 2;
	int y = sceneSize.cy - 130 - 40;
	//創建按钮
	no = CreateWindow(TEXT("mybutton"), TEXT("no"), WS_CHILD,
		x - 160, y, 68, 35, hwnd, (HMENU)No, GetModuleHandle(NULL), NULL);
	score1 = CreateWindow(TEXT("mybutton"), TEXT("score1"), WS_CHILD,
		x - 80, y, 68, 35, hwnd, (HMENU)Score1, GetModuleHandle(NULL), NULL);
	score2 = CreateWindow(TEXT("mybutton"), TEXT("score2"), WS_CHILD,
		x, y, 68, 35, hwnd, (HMENU)Score2, GetModuleHandle(NULL), NULL);
	score3 = CreateWindow(TEXT("mybutton"), TEXT("score3"), WS_CHILD,
		x + 80, y, 68, 35, hwnd, (HMENU)Score3, GetModuleHandle(NULL), NULL);
	discand = CreateWindow(TEXT("mybutton"), TEXT("discard"), WS_CHILD,
		sceneSize.cx - 340, y, 68, 35, hwnd, (HMENU)Discard, GetModuleHandle(NULL), NULL);
	pass = CreateWindow(TEXT("mybutton"), TEXT("pass"), WS_CHILD,
		sceneSize.cx - 260, y, 68, 35, hwnd, (HMENU)Pass, GetModuleHandle(NULL), NULL);
	hint = CreateWindow(TEXT("mybutton"), TEXT("hint"), WS_CHILD,
		sceneSize.cx - 180, y, 68, 35, hwnd, (HMENU)Hint, GetModuleHandle(NULL), NULL);
	//創建相關位圖内存設備環境
	HDC hdc = GetDC(hwnd);
	HINSTANCE hInst = GetModuleHandle(NULL);

	HBITMAP hbitmap = LoadBitmap(hInst, TEXT("background"));
	hbrush = CreatePatternBrush(hbitmap);
	DeleteObject(hbitmap);

	hbmScene = CreateCompatibleBitmap(hdc, sceneSize.cx, sceneSize.cy);
	hbmBkg = CreateCompatibleBitmap(hdc, sceneSize.cx, sceneSize.cy);
	hbmHumanCards = CreateCompatibleBitmap(hdc, 650, 128);
	hbmCardBack = LoadBitmap(hInst, TEXT("cardback"));
	hbmCards = LoadBitmap(hInst, TEXT("cards"));
	hbmNoDiscard = LoadBitmap(hInst, TEXT("nodiscard"));

	hdcScene = CreateCompatibleDC(hdc);
	hdcBkg = CreateCompatibleDC(hdc);
	hdcHumanCards = CreateCompatibleDC(hdc);
	hdcCardBack = CreateCompatibleDC(hdc);
	hdcCards = CreateCompatibleDC(hdc);
	hdcNoDiscard = CreateCompatibleDC(hdc);
	SelectObject(hdcScene, hbmScene);
	SelectObject(hdcBkg, hbmBkg);
	SelectObject(hdcBkg, hbrush);
	SelectObject(hdcHumanCards, hbmHumanCards);
	SelectObject(hdcHumanCards, hbrush);
	SelectObject(hdcCardBack, hbmCardBack);
	SelectObject(hdcCards, hbmCards);
	SelectObject(hdcNoDiscard, hbmNoDiscard);

	ReleaseDC(hwnd, hdc);
}
//顯示遊戲畫面1
void Scene::ShowScene(HDC hdc)
{
	BitBlt(hdcScene, 0, 0, sceneSize.cx, sceneSize.cy, hdcBkg, 0, 0, SRCCOPY);
	DrawComputerCards();
	DrawChars();
	DrawHumanCards(hdcScene);
	BitBlt(hdc, 0, 0, sceneSize.cx, sceneSize.cy, hdcScene, 0, 0, SRCCOPY);
}
//顯示遊戲畫面1
void Scene::ShowScene(HWND hwnd)
{
	HDC hdc = GetDC(hwnd);
	ShowScene(hdc);
	ReleaseDC(hwnd, hdc);
}
//顯示叫地主按钮
void Scene::ShowQuestionBtn()
{
	PostMessage(score1, WM_MYBUTTON, TRUE, 0);
	PostMessage(score2, WM_MYBUTTON, TRUE, 0);

	switch (game->basescore){
	case 2:
		PostMessage(score2, WM_MYBUTTON, FALSE, 0);
	case 1://下落
		PostMessage(score1, WM_MYBUTTON, FALSE, 0);
	}
	ShowWindow(no, SW_SHOW);
	ShowWindow(score1, SW_SHOW);
	ShowWindow(score2, SW_SHOW);
	ShowWindow(score3, SW_SHOW);
}
//隱藏叫地主按钮
void Scene::HideQuestionBtn()
{
	ShowWindow(no, SW_HIDE);
	ShowWindow(score1, SW_HIDE);
	ShowWindow(score2, SW_HIDE);
	ShowWindow(score3, SW_HIDE);
}
//顯示出牌按钮
void Scene::ShowDiscardBtn()
{
	PostMessage(discand, WM_MYBUTTON, FALSE, 0);

	if (!game->lastone)
		PostMessage(pass, WM_MYBUTTON, FALSE, 0);
	else
		PostMessage(pass, WM_MYBUTTON, TRUE, 0);
	ShowWindow(discand, SW_SHOW);
	ShowWindow(pass, SW_SHOW);
	ShowWindow(hint, SW_SHOW);
	InvalidateRgn(hint, NULL, FALSE);
}
//隱藏出牌按钮
void Scene::HideDiscardBtn()
{
	ShowWindow(discand, SW_HIDE);
	ShowWindow(pass, SW_HIDE);
	ShowWindow(hint, SW_HIDE);
}

//繪製背景
void Scene::DrawBackground(void)
{
	PatBlt(hdcBkg, 0, 0, sceneSize.cx, sceneSize.cy, PATCOPY);
	HPEN hpen = CreatePen(PS_SOLID, 3, RGB(192, 192, 192));
	HPEN oldpen = (HPEN)SelectObject(hdcBkg, hpen);
	Rectangle(hdcBkg, 100, -5, sceneSize.cx - 100, sceneSize.cy - 130);
	Rectangle(hdcBkg, 310, 10, 310 + cardSize.cx, 10 + cardSize.cy);
	Rectangle(hdcBkg, 390, 10, 390 + cardSize.cx, 10 + cardSize.cy);
	Rectangle(hdcBkg, 470, 10, 470 + cardSize.cx, 10 + cardSize.cy);

	int i = 0;
	if (game->landlord){//正面顯示地主牌
		for (auto mem : game->landlordcard){
			TransparentBlt(hdcBkg, 310 + 80 * i, 10, cardSize.cx, cardSize.cy,
				hdcCards, cardSize.cx * mem, 0, cardSize.cx, cardSize.cy, RGB(0, 0, 255));
			++i;
		}
	}
	else{//未產生地主，地主牌反面顯示
		for (; i < 3; ++i){
			TransparentBlt(hdcBkg, 310 + 80 * i, 10, cardSize.cx, cardSize.cy,
				hdcCardBack, 0, 0, cardSize.cx, cardSize.cy, RGB(0, 0, 255));
		}
	}

	//BitBlt(hdcScene, 0, 0, sceneSize.cx, sceneSize.cy, hdcBkg, 0, 0, SRCCOPY);

	SelectObject(hdcBkg, oldpen);
	DeleteObject(hpen);
}
//繪製電腦方手牌、打出牌、及“不出”字樣
void Scene::DrawComputerCards(void)
{
	int c, i = 0;

	if (game->status == GAMEOVER){//遊戲結束，所有手牌正面顯示

		for (auto rb = game->player[1]->cards.rbegin(); rb != game->player[1]->cards.rend();++rb){
			TransparentBlt(hdcScene, sceneSize.cx - 50 - cardSize.cx / 2, 65 + 16 * i,
				cardSize.cx, cardSize.cy, hdcCards, cardSize.cx * *rb, 0,
				cardSize.cx, cardSize.cy, RGB(0, 0, 255));
			++i;
		}

		i = 0;
		for (auto rb = game->player[2]->cards.rbegin(); rb != game->player[2]->cards.rend(); ++rb){
			TransparentBlt(hdcScene, (100 - cardSize.cx) / 2, 65 + 16 * i,
				cardSize.cx, cardSize.cy, hdcCards, cardSize.cx * *rb, 0,
				cardSize.cx, cardSize.cy, RGB(0, 0, 255));
			++i;
		}


	}
	else{//否則，手牌反面顯示，並標出剩餘手牌數
		SIZE size;
		TCHAR szText[5];
		HFONT hfont = CreateFont(72, 0, 0, 0, 0, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, TEXT("標楷體"));
		HFONT oldfont = (HFONT)SelectObject(hdcScene, hfont);
		COLORREF color = SetTextColor(hdcScene, RGB(255, 0, 128));
		SetBkMode(hdcScene, TRANSPARENT);

		i = game->player[1]->cards.size();
		if (i){//先顯示牌的背面
			TransparentBlt(hdcScene, sceneSize.cx - 50 - cardSize.cx / 2, 65, cardSize.cx, cardSize.cy,
				hdcCardBack, 0, 0, cardSize.cx, cardSize.cy, RGB(0, 0, 255));

			//然後寫上剩餘牌數
			wsprintf(szText, TEXT("%d"), i);
			GetTextExtentPoint32(hdcScene, szText, wcslen(szText), &size);
			TextOut(hdcScene, sceneSize.cx - 50 - size.cx / 2,
				65 + (cardSize.cy - size.cy) / 2, szText, wcslen(szText));

		}

		i = game->player[2]->cards.size();
		if (i){//顥示一張牌的背面
			TransparentBlt(hdcScene, 50 - cardSize.cx / 2, 65, cardSize.cx, cardSize.cy,
				hdcCardBack, 0, 0, cardSize.cx, cardSize.cy, RGB(0, 0, 255));
			//寫上剩餘牌數
			wsprintf(szText, TEXT("%d"), i);
			GetTextExtentPoint32(hdcScene, szText, wcslen(szText), &size);
			TextOut(hdcScene, 50 - size.cx / 2, 65 + (cardSize.cy - size.cy) / 2,
				szText, wcslen(szText));

		}

		SetTextColor(hdcScene, color);
		SelectObject(hdcScene, oldfont);
		DeleteObject(hfont);
	}

	if (game->player[0]->nodiscard){//顯示“不出”
		TransparentBlt(hdcScene, (sceneSize.cx - 62) / 2, sceneSize.cy - 200,
			63, 27, hdcNoDiscard, 0, 0, 63, 27, RGB(255, 255, 255));
	}
	else{
		i = 0;
		c = game->player[0]->discard.count;
		for (auto rb = game->player[0]->discard.cards.rbegin();
			rb != game->player[0]->discard.cards.rend(); ++rb){//顯示打出的牌
			TransparentBlt(hdcScene, (sceneSize.cx - cardSize.cx - 20 * c + 20) / 2 + 20 * i,
				sceneSize.cy - cardSize.cy - 135, cardSize.cx, cardSize.cy, hdcCards,
				cardSize.cx * *rb, 0, cardSize.cx, cardSize.cy, RGB(0, 0, 255));
			++i;
		}
	}
	if (game->player[1]->nodiscard){//顯示“不出”
		TransparentBlt(hdcScene, sceneSize.cx - 168, 200, 63, 27,
			hdcNoDiscard, 0, 0, 63, 27, RGB(255, 255, 255));
	}
	else{
		i = 0;
		c = game->player[1]->discard.count;
		for (auto rb = game->player[1]->discard.cards.rbegin();
			rb != game->player[1]->discard.cards.rend(); ++rb){//顯示打出的牌
			TransparentBlt(hdcScene, sceneSize.cx - cardSize.cx - 20 * c - 85 + 20 * i,
				160, cardSize.cx, cardSize.cy, hdcCards, cardSize.cx * *rb, 0,
				cardSize.cx, cardSize.cy, RGB(0, 0, 255));
			++i;
		}
	}
	if (game->player[2]->nodiscard){
		TransparentBlt(hdcScene, 105, 200, 63, 27,
			hdcNoDiscard, 0, 0, 63, 27, RGB(255, 255, 255));
	}
	else{
		i = 0;
		for (auto rb = game->player[2]->discard.cards.rbegin();
			rb != game->player[2]->discard.cards.rend(); ++rb){//顯示打出的牌
			TransparentBlt(hdcScene, 105 + 20 * i, 160, cardSize.cx, cardSize.cy, hdcCards,
				cardSize.cx * *rb, 0, cardSize.cx, cardSize.cy, RGB(0, 0, 255));
			++i;
		}
	}
}
//繪製玩家的牌
void Scene::DrawHumanCards(HDC hdc, int highlight)
{
	PatBlt(hdcHumanCards, 0, 0, sceneSize.cx, sceneSize.cy, PATCOPY);

	int i = 0, y1,
		c = game->player[0]->cards.size(),
		x = (650 - cardSize.cx - 22 * c + 22) / 2,
		y = 128 - cardSize.cy - 15;

	for (auto rb = game->player[0]->cards.rbegin(); rb != game->player[0]->cards.rend(); ++rb){//顯示玩家手牌
		if (game->player[0]->selection.cards.find(*rb) !=
			game->player[0]->selection.cards.end())//將已選擇的牌上移一段，突出顯示
			y1 = y - 15;
		else
			y1 = y;
		TransparentBlt(hdcHumanCards, x + 22 * i, y1, cardSize.cx, cardSize.cy, hdcCards,
			cardSize.cx * *rb, 0, cardSize.cx, cardSize.cy, RGB(0, 0, 255));
		//if (mem == highlight){
		//	HPEN pen = CreatePen(PS_SOLID, 3, RGB(0, 255, 255));
		//	HPEN oldpen = (HPEN)SelectObject(hdcScene, pen);
		//	SelectObject(hdcScene, GetStockObject(NULL_BRUSH));
		//	Rectangle(hdcScene, x + 22 * i, y1, x + 22 * i+cardSize.cx, y1+cardSize.cy);
		//	SelectObject(hdcScene, oldpen);
		//	DeleteObject(pen);
		//	}
		++i;
	}
	BitBlt(hdc, 100, 412, 650, 128, hdcHumanCards, 0, 0, SRCCOPY);
}
//繪製玩家牌的另一種重載形式
void Scene::DrawHumanCards(HWND hwnd, int highlight)
{
	HDC hdc = GetDC(hwnd);
	DrawHumanCards(hdc);
	ReleaseDC(hwnd, hdc);
}

//繪製相關字體
void Scene::DrawChars()
{
	HFONT hfont, oldfont;
	COLORREF color = SetTextColor(hdcScene, RGB(255, 255, 0));
	SetBkMode(hdcScene, TRANSPARENT);
	TCHAR szText[15];
	UINT textalign;

	switch (game->status){
	case GETLANDLORD://叫地主階段，顯示是否叫地主及分數
		hfont = CreateFont(28, 0, 0, 0, 0, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, TEXT("標楷體"));
		oldfont = (HFONT)SelectObject(hdcScene, hfont);
		for (int i = game->questioned, j = game->callbegin; i > 0; --i, j = (j + 1) % 3){
			int x, y;

			switch (j){
			case 0://玩家
				textalign = SetTextAlign(hdcScene, TA_CENTER);
				x = sceneSize.cx / 2;
				y = sceneSize.cy - 200;
				break;
			case 1://電腦
				textalign = SetTextAlign(hdcScene, TA_RIGHT);
				x = sceneSize.cx - 105;
				y = 200;
				break;
			case 2://電腦
				textalign = SetTextAlign(hdcScene, TA_LEFT);
				x = 105;
				y = 200;
				break;
			}
			if (game->callscore[j] == 0)
				TextOut(hdcScene, x, y, szText, wsprintf(szText, TEXT("不叫")));
			else
				TextOut(hdcScene, x, y, szText, wsprintf(szText, TEXT("%d分"), game->callscore[j]));
			SetTextAlign(hdcScene, textalign);
		}
		SelectObject(hdcScene, oldfont);
		DeleteObject(hfont);//下落
	case NOTSTART://顯示電腦和玩家字樣
		hfont = CreateFont(30, 0, 0, 0, 0, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, TEXT("標楷體"));
		oldfont = (HFONT)SelectObject(hdcScene, hfont);
		textalign = SetTextAlign(hdcScene, TA_CENTER);

		TextOut(hdcScene, 50, sceneSize.cy - cardSize.cy, szText,
			wsprintf(szText, TEXT("%s"), TEXT("玩家")));
		TextOut(hdcScene, sceneSize.cx - 50, 10, szText, wsprintf(szText, TEXT("%s"), TEXT("電腦")));
		TextOut(hdcScene, 50, 10, szText, wsprintf(szText, TEXT("%s"), TEXT("電腦")));

		SetTextAlign(hdcScene, textalign);
		SelectObject(hdcScene, oldfont);
		DeleteObject(hfont);
		break;
	case SENDLANDLORDCARD:
	case DISCARD:
	case GAMEOVER:
		//給地主發牌、出牌及遊戲結束時顯示分數、倍率、地主和農民
		hfont = CreateFont(30, 0, 0, 0, 0, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, TEXT("標楷體"));
		oldfont = (HFONT)SelectObject(hdcScene, hfont);
		textalign = SetTextAlign(hdcScene, TA_CENTER);

		TextOut(hdcScene, 50, sceneSize.cy - cardSize.cy, szText,
			wsprintf(szText, TEXT("%s"), game->landlord == game->player[0] ?
			TEXT("地主") : TEXT("農民")));
		TextOut(hdcScene, sceneSize.cx - 50, 10, szText, wsprintf(szText, TEXT("%s"),
			game->landlord == game->player[1] ? TEXT("地主") : TEXT("農民")));
		TextOut(hdcScene, 50, 10, szText, wsprintf(szText, TEXT("%s"),
			game->landlord == game->player[2] ? TEXT("地主") : TEXT("農民")));
		SelectObject(hdcScene, oldfont);
		DeleteObject(hfont);

		hfont = CreateFont(20, 0, 0, 0, 0, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, TEXT("標楷體"));
		oldfont = (HFONT)SelectObject(hdcScene, hfont);

		TextOut(hdcScene, sceneSize.cx / 2, 15 + cardSize.cy, szText,
			wsprintf(szText, TEXT("%d分 %d倍"), game->basescore, game->times));

		SetTextAlign(hdcScene, textalign);
		SelectObject(hdcScene, oldfont);
		DeleteObject(hfont);
		break;
	}

	hfont = CreateFont(20, 0, 0, 0, 0, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, TEXT("標楷體"));
	oldfont = (HFONT)SelectObject(hdcScene, hfont);
	textalign = SetTextAlign(hdcScene, TA_CENTER);
	//各玩家分數
	TextOut(hdcScene, 50, sceneSize.cy - 66, szText,
		wsprintf(szText, TEXT("%d"), game->player[0]->score));
	TextOut(hdcScene, sceneSize.cx - 50, 36, szText,
		wsprintf(szText, TEXT("%d"), game->player[1]->score));
	TextOut(hdcScene, 50, 36, szText,
		wsprintf(szText, TEXT("%d"), game->player[2]->score));

	SetTextAlign(hdcScene, textalign);
	SelectObject(hdcScene, oldfont);
	DeleteObject(hfont);
}
//繪製遊戲結束畫面
void Scene::DrawResult(void)
{

}
//判斷某一點上是否有牌，如有牌，返回該牌的值（0-53）
int Scene::PointInWhich(POINT point)
{
	auto human = game->player[0];

	int c = human->cards.size(),
		x = (sceneSize.cx - cardSize.cx - 22 * c + 22) / 2,
		y = sceneSize.cy - cardSize.cy - 15;
	RECT rect;
	auto b = human->cards.begin();

	for (int i = c; i > 0 && b != human->cards.end(); --i, ++b){
		if (human->selection.cards.find(*b) != human->selection.cards.end())
			rect.top = y - 15;
		else
			rect.top = y;
		rect.left = x + 22 * (i - 1);
		rect.right = rect.left + cardSize.cx;
		rect.bottom = rect.top + cardSize.cy;
		if (PtInRect(&rect, point))
			return *b;
	}
	return -1;
}
//待增加的功能，以便鼠标指针从牌上经过时，相应的牌面有所反应
void Scene::MouseMove(POINT point)
{
	//BitBlt(hdcScene, 0, 0, sceneSize.cx, sceneSize.cy, hdcBkg, 0, 0, SRCCOPY);
	//DrawComputerCards();
	//DrawHumanCards(PointInWhich(point));
	//DrawChars();
	InvalidateRect(GetParent(no), NULL, FALSE);
}
//當選擇某張牌時
void Scene::SelectCard(POINT point)
{
	int num = PointInWhich(point);
	if (num >= 0){
		//if (game->player[0]->selection.cards.find(num) !=
		//	game->player[0]->selection.cards.end())
		//	game->player[0]->selection.DeleteNumber(num);
		//	else
		if (game->player[0]->selection.cards.find(num) ==
			game->player[0]->selection.cards.end())
			game->player[0]->selection.AddNumber(num);
		PostMessage(discand, WM_MYBUTTON, TRUE, 0);
		DrawHumanCards(GetParent(no));
	}

}
//當取消選擇某張牌時
void Scene::DeleteCard(POINT point)
{
	int num = PointInWhich(point);
	if (num >= 0){
		game->player[0]->selection.DeleteNumber(num);
		if (game->player[0]->selection.count == 0)
			PostMessage(discand, WM_MYBUTTON, FALSE, 0);
		DrawHumanCards(GetParent(no));
	}
}