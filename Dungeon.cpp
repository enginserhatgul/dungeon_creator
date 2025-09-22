#include <iostream>
#include <vector>
#include <string>
#include <random>
#include <cstdint>
#include <sstream>
#include <algorithm>
#include <utility>
#include <limits>
#include <numeric>

using namespace std;

struct RoomSize { int width, height; RoomSize(int w=1,int h=1):width(w),height(h){} };
struct Position { int x,y; Position(int xx=0,int yy=0):x(xx),y(yy){} };

struct Room {
    int Id{0};
    RoomSize Size{1,1};
    Position Pos{0,0};
    Position Center() const {
        int cx = Pos.x + max(0, (Size.height - 1) / 2);
        int cy = Pos.y + max(0, (Size.width  - 1) / 2);
        return Position(cx, cy);
    }
};

struct DungeonCreator {
    static constexpr int rows = 30;
    static constexpr int cols = 16;

    vector<vector<int>>  matrix  {rows, vector<int>(cols, 0)};   
    vector<vector<bool>> corridor{rows, vector<bool>(cols, false)};

    mt19937 rng{ mt19937(random_device{}()) };

    bool InBounds(int r, int c) const { return r>=0 && r<rows && c>=0 && c<cols; }

    bool PlaceRoom(const Room& room, int padding=1) {
        if (room.Pos.x < 0 || room.Pos.y < 0 ||
            room.Pos.x + room.Size.height > rows ||
            room.Pos.y + room.Size.width  > cols) return false;

        int x0 = room.Pos.x - padding, y0 = room.Pos.y - padding;
        int x1 = room.Pos.x + room.Size.height + padding - 1;
        int y1 = room.Pos.y + room.Size.width  + padding - 1;

        for (int i=x0;i<=x1;++i) for (int j=y0;j<=y1;++j)
            if (InBounds(i,j) && matrix[i][j]!=0) return false;

        for (int i=0;i<room.Size.height;++i)
            for (int j=0;j<room.Size.width;++j)
                matrix[room.Pos.x+i][room.Pos.y+j]=room.Id;
        return true;
    }

    void CarveLineY(int row, int col0, int col1) {
        int step = (col1>=col0)?1:-1;
        for (int c=col0; c!=col1+step; c+=step)
            if (InBounds(row,c) && matrix[row][c]==0) corridor[row][c]=true;
    }
    void CarveLineX(int col, int row0, int row1) {
        int step = (row1>=row0)?1:-1;
        for (int r=row0; r!=row1+step; r+=step)
            if (InBounds(r,col) && matrix[r][col]==0) corridor[r][col]=true;
    }
    void CarveLCorridor(Position a, Position b) {
        uniform_int_distribution<int> coin(0,1);
        bool horizontalFirst = (coin(rng)==0);
        if (horizontalFirst) { CarveLineY(a.x, a.y, b.y); CarveLineX(b.y, a.x, b.x); }
        else                 { CarveLineX(a.y, a.x, b.x); CarveLineY(b.x, a.y, b.y); }
    }

    vector<Room> CreateDungeon() {
        uniform_int_distribution<int> roomCountDist(3,5);
        int targetRooms = roomCountDist(rng);

        int minW=4,maxW=7, minH=4,maxH=7;
        uniform_int_distribution<int> wdist(minW,maxW);
        uniform_int_distribution<int> hdist(minH,maxH);

        int nextId=1;
        vector<Room> rooms;
        int attempts=400;

        while ((int)rooms.size()<targetRooms && attempts-- > 0) {
            int w = wdist(rng), h = hdist(rng);
            uniform_int_distribution<int> xdist(1, max(1, rows - h - 1));
            uniform_int_distribution<int> ydist(1, max(1, cols - w - 1));
            Room r; 
            r.Id = 1 + ((nextId-1)%9); 
            r.Size = RoomSize(w,h); 
            r.Pos = Position(xdist(rng), ydist(rng));
            if (PlaceRoom(r,1)) { rooms.push_back(r); nextId++; }
        }

       
        if ((int)rooms.size() >= 2) {

            int start=0;
            for (int i=1;i<(int)rooms.size();++i)
                if (rooms[i].Pos.y < rooms[start].Pos.y ||
                   (rooms[i].Pos.y==rooms[start].Pos.y && rooms[i].Pos.x < rooms[start].Pos.x)) start=i;

            vector<char> inTree(rooms.size(), 0);
            inTree[start]=1;
            int edgesAdded = 0;

            while (edgesAdded < (int)rooms.size()-1) {
                long bestd = LLONG_MAX;
                int u=-1, v=-1;
                for (int i=0;i<(int)rooms.size();++i) if (inTree[i]) {
                    auto A = rooms[i].Center();
                    for (int j=0;j<(int)rooms.size();++j) if (!inTree[j]) {
                        auto B = rooms[j].Center();
                        long dx=A.x-B.x, dy=A.y-B.y; 
                        long d2 = dx*dx + dy*dy;
                        if (d2 < bestd) { bestd=d2; u=i; v=j; }
                    }
                }
                if (u==-1 || v==-1) break; 
                CarveLCorridor(rooms[u].Center(), rooms[v].Center());
                inTree[v]=1;
                edgesAdded++;
            }
        }
        return rooms;
    }
};

static const string TL = u8"╔";
static const string TM = u8"╦";
static const string TR = u8"╗";
static const string ML = u8"╠";
static const string MM = u8"╬";
static const string MR = u8"╣";
static const string BL = u8"╚";
static const string BM = u8"╩";
static const string BR = u8"╝";
static const string H3 = u8"───";
static const string V  = u8"║";

static const char* const RED   = "\x1b[31m";
static const char* const GREEN = "\x1b[32m";
static const char* const RESET = "\x1b[0m";

static void printSep(const string& L, const string& M, const string& R, int cols) {
    cout << L;
    for (int x=0;x<cols;++x) {
        cout << H3;
        if (x<cols-1) cout << M;
    }
    cout << R << "\n";
}

static void PrintMatrix(const vector<vector<int>>& matrix,
                        const vector<vector<bool>>& corridor) {
    const int rows = (int)matrix.size();
    const int cols = (int)matrix[0].size();

    printSep(TL, TM, TR, cols);
    for (int i=0;i<rows;++i) {
        cout << V;
        for (int j=0;j<cols;++j) {
            string visible;
            if (matrix[i][j]!=0)      visible = to_string(matrix[i][j]);
            else if (corridor[i][j])  visible = "x";
            else                      visible = " ";
            string colored = visible;
            if (matrix[i][j]!=0)      colored = string(RED)   + visible + RESET;
            else if (corridor[i][j])  colored = string(GREEN) + visible + RESET;
            if (visible.size()==1)      cout << ' ' << colored << ' ' << V;
            else if (visible.size()==2) cout << ' ' << colored << V;
            else                        cout << colored.substr(0,3) << V;
        }
        cout << "\n";
        if (i<rows-1) printSep(ML, MM, MR, cols);
    }
    printSep(BL, BM, BR, cols);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    DungeonCreator dc;
    auto rooms = dc.CreateDungeon();
    PrintMatrix(dc.matrix, dc.corridor);
    return 0;
}
