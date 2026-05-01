extends Node
# Exemplo básico de uso da extensão MongoDB

var mongo = MongoClient.new()

func _ready():
    print("=== MongoDB Extension - Basic Example ===")
    
    # Conectar ao banco de dados
    var connected = mongo.connect("mongodb://localhost:27017", "mmorpg")
    
    if connected:
        print("✅ Connected to MongoDB!")
        
        # Inserir um documento
        var player = {
            "name": "Hero",
            "level": 1,
            "experience": 0,
            "health": 100,
            "mana": 50,
            "position": {"x": 100, "y": 200},
            "created_at": "2026-04-14"
        }
        
        if mongo.insert_one("players", player):
            print("✅ Player inserted successfully!")
        else:
            print("❌ Failed to insert player: " + mongo.get_last_error())
        
        # Buscar um jogador
        var query = {"name": "Hero"}
        var result = mongo.find_one("players", query)
        
        if result.get("success", false):
            if result.get("data", "") != "":
                print("✅ Found player: " + result["data"])
            else:
                print("⚠️  No player found")
        else:
            print("❌ Search failed: " + result.get("error", "Unknown error"))
        
        # Contar documentos
        var count = mongo.count_documents("players", {})
        print(f"✅ Total players in database: {count}")
        
        # Desconectar
        mongo.disconnect()
        print("✅ Disconnected")
    else:
        print("❌ Failed to connect: " + mongo.get_last_error())
