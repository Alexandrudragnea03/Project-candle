#include <iostream>
#include <vector>
#include <string>
#include <SFML/Graphics.hpp>
#include <fstream>
#include <algorithm>

const float tilesize = 40.f;

//spostata fuori da Candle per poterla riutilizzare anche con altri oggetti senza ripeterla
bool CheckCollision(sf::Vector2f posA, sf::Vector2f sizeA, sf::Vector2f posB, sf::Vector2f sizeB) {
    if ((posA.x + sizeA.x > posB.x) && (posA.x < posB.x + sizeB.x)
        && (posA.y + sizeA.y > posB.y) && (posA.y < posB.y + sizeB.y))
        return true;
    else
        return false;
}

//funzione per estrarre il .txt e trasformarlo in un vettore di stringhe
std::vector<std::string> maploader(const std::string& filename) {
    std::vector<std::string> leveldata;
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << filename << std::endl;
        return leveldata;
    }
    std::string linea;
    while (std::getline(file, linea)) {
        leveldata.push_back(linea);
    }
    file.close();
    return leveldata;
};

//struct che crea e disegna i blocchi della mappa, ciascuno con propria pos e size
struct Block {
    sf::Vector2f position;
    sf::Vector2f size;
    Block(sf::Vector2f pos, sf::Vector2f sz) : position(pos), size(sz) {}
    void draw(sf::RenderWindow& window) {
        sf::RectangleShape shape(size);
        shape.setPosition(position);
        shape.setFillColor(sf::Color(100, 100, 100));
        shape.setOutlineThickness(1.f);
        shape.setOutlineColor(sf::Color(60, 60, 60));

        window.draw(shape);
    }
};

//Struct che aggiunge la cera per ricaricare la candela
struct Wax {
    sf::Vector2f position;
    sf::Vector2f size;
    bool collected = false;
    Wax(sf::Vector2f pos, sf::Vector2f sz) : position(pos), size(sz) {}

    void draw(sf::RenderWindow& window) {
        if (collected) return;
        sf::RectangleShape shape(size);
        shape.setPosition(position);
        shape.setFillColor(sf::Color(255, 240, 170));
        window.draw(shape);
    }
};

//Struct che aggiunge le gocce d'acqua come pericolo ambientale
struct drop{
    sf::Vector2f spawnPos;
    sf::Vector2f position;
    sf::Vector2f size;
    float speed = 150.f;
    drop(sf::Vector2f pos, sf::Vector2f sz) : spawnPos(pos), position(pos), size(sz) {}
    
    void update(float deltaTime,std::vector<Block>& blocks, float mapHeight){
        position.y += speed * deltaTime;
        if (position.y > mapHeight) {
            position = spawnPos;
            return;
        }
        for (const auto& block : blocks) {
            if (CheckCollision(position, size, block.position, block.size)) {
                position = spawnPos;
                return;
            }
        }
    }
    void draw(sf::RenderWindow& window) {
        sf::RectangleShape shape(size);
        shape.setPosition(position);
        shape.setFillColor(sf::Color(100, 80, 255));
        window.draw(shape);
    }
};
//struct che crea la mappa di gioco, dato un .txt
struct Map {
    std::vector<Block> blocks; 
    std::vector<Wax> waxes;
    std::vector<drop> drops;
    float MapWidth = 0.f;
    float MapHeight = 0.f;

    Map(const std::vector<std::string>& data, float TileSize) {
        if (!data.empty()){
            MapWidth = data[0].size() * TileSize;
            MapHeight = data.size() * TileSize;
        }
        for (size_t y = 0; y < data.size(); y++){
            for (size_t x = 0; x < data[y].size(); x++){
                if (data[y][x] == '#') {
                    sf::Vector2f BlockPos(x * TileSize, y * TileSize);
                    sf::Vector2f BlockSize(TileSize, TileSize);
                    blocks.push_back(Block(BlockPos, BlockSize));
                }
                else if (data[y][x] == 'W') {
                    float WaxSize = 20.f;
                    float offset = (TileSize - WaxSize) / 2.f;
                    sf::Vector2f WaxPos(x * TileSize + offset, y * TileSize + offset);
                    waxes.push_back(Wax(WaxPos, sf::Vector2f(WaxSize, WaxSize)));
                }
                else if (data[y][x] == 'D') {
                    sf::Vector2f dropSz(10.f, 10.f);
                    float offset = (TileSize - dropSz.x) / 2.f;
                    sf::Vector2f dropPos(x * TileSize + offset, y * TileSize + 2.f);
                    drops.push_back(drop(dropPos, dropSz));
                }
            }
        }
    }
    void draw(sf::RenderWindow& window, const sf::View& camera) {
        sf::Vector2f viewSize = camera.getSize();
        sf::Vector2f viewCenter = camera.getCenter() - viewSize / 2.f;
        for (auto& block : blocks) {
            if (CheckCollision(block.position, block.size, viewCenter, viewSize)) {
                block.draw(window);
            }
        }
        for (auto& wax : waxes) {
            if (CheckCollision(wax.position, wax.size, viewCenter, viewSize)) {
                wax.draw(window);
            }
        }
        for (auto& drop : drops) {
            if (CheckCollision(drop.position, drop.size, viewCenter, viewSize)) {
                drop.draw(window);
            }
        }
    }

    void update(float deltaTime) {
        for (auto& drop : drops) {
            drop.update(deltaTime, blocks, MapHeight);
        }
    }
};

//Struct che aggiunge il personaggio del giocatore, con tutte le feature presenti
struct Candle {
    //posizione, dimensione e velocita' della candela
    sf::Vector2f position;
    sf::Vector2f size;
    sf::Vector2f Velocity;
    float speed;
    //attributi di gravita' e salto
    float gravity = 500.f;
    float jumpforce = -450.f;
    bool grounded = false;
    //attributi per lo scioglimento
    float melting_rate = 0.2f;
    float min_Height = 10.f;
    float max_Height;
    //valori di base e bonus massimo
    float base_speed = 200.f;
    float bonus_speed = 100.f;
    float base_jumpforce = -450.f;
    float bonus_jumpforce = -100.f;
    //iframe e stato della candela
    bool alive = true;
    float iframe_duration = 1.f;

    Candle(sf::Vector2f pos, sf::Vector2f sz) : position(pos), size(sz), Velocity(0.f, 0.f), max_Height(sz.y) {
        update_attributes();
    }

    float get_t() { //t e' un valore che determina la percentuale di scioglimento della candela, da 0 a 1, dove 1 vuol dire che e' intera e 0 che si e' completamente sciolta
        if (max_Height <= min_Height) {
            return 0.f;
        }
        float t = (size.y - min_Height) / (max_Height - min_Height);
        return std::clamp(t, 0.f, 1.f);
    }

    //aggiorna gli attributi della candela in base al valore di t
    void update_attributes() {
        float t = get_t();
        float lightness = 1.f - t;
        speed = base_speed + lightness * bonus_speed;
        jumpforce = base_jumpforce + lightness * bonus_jumpforce;
    } 

    //aggiunge cera alla candela
    void add_wax(float amount) {
        float newHeight = std::min(size.y + amount, max_Height);
        float growth = newHeight - size.y;
        size.y = newHeight;
        position.y -= growth;
        update_attributes();
    }

    //gestisce il danno che subisce la candela
    void take_damage(float damage){
        if (iframe_duration > 0.f || !alive) {
            return;
        }
        if (size.y - damage <= min_Height) {
            size.y = min_Height;
            alive = false;
        } else {
            size.y -= damage;
        }
        iframe_duration = 1.f;
        update_attributes();
    }
    
    //azioni che puo'svolgere il giocatore 
    void Input(){
        Velocity.x = 0.f;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space) && grounded) {
            Velocity.y = jumpforce;
            grounded = false;
        }
        if (!sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space) && Velocity.y < 0.f) { //permette alla candela di rallentare se space viene rilasciato a mezz'aria
                Velocity.y = Velocity.y * 0.75f;
            }

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) {
            Velocity.x -= speed;
        }

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) {
            Velocity.x += speed;
        }
    }

    //gestisce la fisica della candela
    void Update(float deltaTime, const std::vector<Block>& blocks, std::vector<Wax>& Waxes, std::vector<drop>& drops) {
        if (!alive) {
            return;
        }
        if (iframe_duration > 0.f) {
            iframe_duration -= deltaTime;
        }

        position.x += Velocity.x * deltaTime;
        if (size.y > min_Height) {
            size.y -= melting_rate * deltaTime;
            if (size.y < min_Height) {
                size.y = min_Height;
            }
        }
        update_attributes();

        for (const auto& block : blocks) {
            if (CheckCollision(position, size, block.position, block.size)) {
                if (Velocity.x > 0.f) {
                    position.x = block.position.x - size.x;
                } else if (Velocity.x < 0.f) {
                    position.x = block.position.x + block.size.x;
                }
                Velocity.x = 0.f;
            }
        }
        
        Velocity.y += gravity * deltaTime;
        position.y += Velocity.y * deltaTime;
        grounded = false;
        for (const auto& block : blocks) {
            if (CheckCollision(position, size, block.position, block.size)) {
                if (Velocity.y > 0.f) {
                    position.y = block.position.y - size.y;
                    grounded = true;
                    Velocity.y = 0.f;
                } else if (Velocity.y < 0.f) {
                    position.y = block.position.y + block.size.y;
                    Velocity.y = 0.f;
                }
            }
        }

        for (auto& wax : Waxes) {
            if (!wax.collected && CheckCollision(position, size, wax.position, wax.size)) {
                wax.collected = true;
                add_wax(15.f);
            }
        }
        for (auto& drop : drops){
            if (CheckCollision(position, size, drop.position, drop.size)) {
                take_damage(10.f);
                drop.position = drop.spawnPos;
            }
        }
    }

    void Draw(sf::RenderWindow& window) {
        sf::RectangleShape candleShape(size);
        candleShape.setPosition(position);
        sf::Color candleColor(255, 220, 100);
        candleShape.setFillColor(candleColor);
        window.draw(candleShape);
    }
};

//aggiorna la camera in base alla posizione del giocatore, senza farla uscire dai limiti della mappa
void updatecamera(sf::View& camera, sf::Vector2f player, float MapWidth, float MapHeight) {
    float minx = camera.getSize().x / 2.f;
    float maxx = MapWidth - minx;
    float miny = camera.getSize().y / 2.f;
    float maxy = MapHeight - miny;
    float camx = std::clamp(player.x, minx, maxx);
    float camy = std::clamp(player.y, miny, maxy);
    camera.setCenter({camx, camy});
}

int main(){
    sf::RenderWindow window(sf::VideoMode({960u, 680u}), "Project Candle - v0.8");
    sf::View camera(sf::FloatRect(sf::Vector2f(0.f, 0.f), sf::Vector2f(960.f, 680.f)));
    sf::Clock clock;
    /*
    ----------
    da modificare in futuro i valori della candela
    ----------
    */
    Candle player(sf::Vector2f(200.f, 3850.f), sf::Vector2f(20.f, 50.f));

    Map gameMap(maploader("resources/level1.txt"), tilesize);

    window.setFramerateLimit(60);

    while (window.isOpen()) {
        float deltaTime = clock.restart().asSeconds();
        if (deltaTime > 0.05f){ //per evitare che la candela si teletrasporti se si sposta la finestra di gioco
            deltaTime = 0.05f;
        }
        while (const std::optional<sf::Event> event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>())
            window.close();
        }

        player.Input();
        gameMap.update(deltaTime);
        player.Update(deltaTime, gameMap.blocks, gameMap.waxes, gameMap.drops);
        updatecamera(camera, player.position, gameMap.MapWidth, gameMap.MapHeight);
        window.setView(camera);
        window.clear(sf::Color(30, 30, 30));
        gameMap.draw(window, camera);
        player.Draw(window);
        window.display();
    }
}