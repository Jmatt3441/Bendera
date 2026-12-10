#pragma once
// Minimal SFML-shaped adapter for Bendera's existing gameplay, backed by raylib.
#include <raylib.h>
#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <chrono>
#include <vector>
#include <type_traits>
namespace sf {
struct Vector2f { float x=0,y=0; };
struct Vector2u { unsigned x=0,y=0; };
struct FloatRect {
 Vector2f position{},size{};
 FloatRect()=default;
 FloatRect(Vector2f p,Vector2f s):position(p),size(s){}
 std::optional<FloatRect> findIntersection(const FloatRect& b) const {
 float x=std::max(position.x,b.position.x),y=std::max(position.y,b.position.y);
 float r=std::min(position.x+size.x,b.position.x+b.size.x),d=std::min(position.y+size.y,b.position.y+b.size.y);
 if(r<=x||d<=y)return {}; return FloatRect{{x,y},{r-x,d-y}};
 }
};
struct Color { unsigned char r,g,b,a; constexpr Color(unsigned char r=255,unsigned char g=255,unsigned char b=255,unsigned char a=255):r(r),g(g),b(b),a(a){} operator ::Color() const{return {r,g,b,a};} static const Color White,Red,Magenta,Yellow; };
inline const Color Color::White{255,255,255},Color::Red{255,0,0},Color::Magenta{255,0,255},Color::Yellow{255,255,0};
struct Time { float seconds; float asSeconds()const{return seconds;} };
class Clock { using C=std::chrono::steady_clock; C::time_point start=C::now(); public: Time getElapsedTime()const{return {std::chrono::duration<float>(C::now()-start).count()};} Time restart(){auto t=getElapsedTime();start=C::now();return t;} };
class RectangleShape { Vector2f p{},s{}; Color c{}; public: void setSize(Vector2f v){s=v;} Vector2f getSize()const{return s;} void setPosition(Vector2f v){p=v;} Vector2f getPosition()const{return p;} void move(Vector2f v){p.x+=v.x;p.y+=v.y;} void setFillColor(Color v){c=v;} FloatRect getGlobalBounds()const{return {p,s};} void paint()const{DrawRectangleRec({p.x,p.y,s.x,s.y},c);} };
class CircleShape { Vector2f p{};float r=0,outline=0;Color c{},oc{};public: void setRadius(float v){r=v;} void setPosition(Vector2f v){p=v;} void setFillColor(Color v){c=v;} void setOutlineThickness(float v){outline=v;} void setOutlineColor(Color v){oc=v;} FloatRect getGlobalBounds()const{return {{p.x-outline,p.y-outline},{2*(r+outline),2*(r+outline)}};} void paint()const{DrawCircleV({p.x+r,p.y+r},r+outline,oc);DrawCircleV({p.x+r,p.y+r},r,c);} };
class Texture { public: std::shared_ptr<::Texture2D> data; bool loadFromFile(const std::string& path){auto t=LoadTexture(path.c_str());if(!t.id)return false;data=std::shared_ptr<::Texture2D>(new ::Texture2D(t),[](::Texture2D* p){if(IsWindowReady())UnloadTexture(*p);delete p;});return true;} };
class Sprite { std::shared_ptr<::Texture2D> t;Vector2f p{},scale{1,1},origin{}; public: explicit Sprite(const Texture& v):t(v.data){} void setTexture(const Texture& v,bool=false){t=v.data;} void setScale(Vector2f v){scale=v;} void setOrigin(Vector2f v){origin=v;} void setPosition(Vector2f v){p=v;} FloatRect getLocalBounds()const{return {{0,0},{t?float(t->width):0,t?float(t->height):0}};} FloatRect getGlobalBounds()const{auto s=getLocalBounds().size;return {{p.x-origin.x*scale.x+std::min(0.f,s.x*scale.x),p.y-origin.y*scale.y+std::min(0.f,s.y*scale.y)},{std::abs(s.x*scale.x),std::abs(s.y*scale.y)}};} void paint()const{if(!t)return;auto b=getGlobalBounds();DrawTexturePro(*t,{0,0,float(t->width)*(scale.x<0?-1:1),float(t->height)*(scale.y<0?-1:1)},{b.position.x,b.position.y,b.size.x,b.size.y},{0,0},0,WHITE);} };
class Font { public: ::Font value{}; bool openFromFile(const std::string& p){value=LoadFontEx(p.c_str(),72,nullptr,0);return value.texture.id!=0;} };
class Text { const Font& f;std::string s;float size;Vector2f p{};Color c{}; public: Text(const Font& f,std::string s,unsigned size):f(f),s(std::move(s)),size(size){} void setFillColor(Color v){c=v;} void setPosition(Vector2f v){p=v;} void paint()const{DrawTextEx(f.value.texture.id?f.value:GetFontDefault(),s.c_str(),{p.x,p.y},size,1,c);} };
class View { public: Vector2f center{},size{}; explicit View(FloatRect r):center{r.position.x+r.size.x/2,r.position.y+r.size.y/2},size(r.size){} void setCenter(Vector2f v){center=v;} };
struct VideoMode { Vector2u size; explicit VideoMode(Vector2u s):size(s){} };
struct Keyboard { enum class Key {Left=KEY_LEFT,Right=KEY_RIGHT,Space=KEY_SPACE,X=KEY_X,Enter=KEY_ENTER,Escape=KEY_ESCAPE}; static bool isKeyPressed(Key k){return IsKeyDown(int(k));} };
struct Event { struct Closed{};struct KeyPressed{Keyboard::Key code;};std::optional<KeyPressed> key;bool closed=false;template<class T>bool is()const{return std::is_same_v<T,Closed>&&closed;} template<class T>const T* getIf()const{if constexpr(std::is_same_v<T,KeyPressed>)return key?&*key:nullptr;else return nullptr;} };
class RenderWindow { bool open=true,mode=false;View base;public: RenderWindow(VideoMode v,const char* title):base(FloatRect{{0,0},{float(v.size.x),float(v.size.y)}}){InitWindow(v.size.x,v.size.y,title);SetExitKey(KEY_NULL);} void setFramerateLimit(unsigned n){SetTargetFPS(n);} bool isOpen()const{return open;} void close(){open=false;} std::optional<Event> pollEvent(){int k=GetKeyPressed();if(k)return Event{Event::KeyPressed{static_cast<Keyboard::Key>(k)},false};return {};} void clear(Color c){BeginDrawing();ClearBackground(c);} void setView(const View& v){if(mode)EndMode2D();BeginMode2D({{base.size.x/2,base.size.y/2},{v.center.x,v.center.y},0,1});mode=true;} View getDefaultView()const{return base;} template<class T>void draw(const T& t){t.paint();} void display(){if(mode){EndMode2D();mode=false;}EndDrawing();} };
}
