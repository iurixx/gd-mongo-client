#include "mongo_client.h"
#include <godot_cpp/core/class_db.hpp>
#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/array.hpp>
#include <bsoncxx/json.hpp>
#include <bsoncxx/types.hpp>
#include <bsoncxx/oid.hpp>
#include <bsoncxx/exception/exception.hpp>
#include <mongocxx/exception/operation_exception.hpp>

using bsoncxx::builder::basic::kvp;
using bsoncxx::builder::basic::make_document;
using bsoncxx::builder::basic::make_array;

mongocxx::instance MongoClient::instance{};

MongoClient::MongoClient() : client(nullptr), connected(false) {}

MongoClient::~MongoClient() {
    if (connected && client) {
        disconnect();
    }
}

void MongoClient::_bind_methods() {
    // Connection methods
    ClassDB::bind_method(D_METHOD("connect", "uri", "database"), &MongoClient::connect);
    ClassDB::bind_method(D_METHOD("is_connected"), &MongoClient::is_connected);
    ClassDB::bind_method(D_METHOD("disconnect"), &MongoClient::disconnect);

    // Basic operation methods
    ClassDB::bind_method(D_METHOD("find_one", "collection", "query"), &MongoClient::find_one);
    ClassDB::bind_method(D_METHOD("find_many", "collection", "query", "limit"), &MongoClient::find_many, -1);
    ClassDB::bind_method(D_METHOD("insert_one", "collection", "document"), &MongoClient::insert_one);
    ClassDB::bind_method(D_METHOD("insert_many", "collection", "documents"), &MongoClient::insert_many);
    ClassDB::bind_method(D_METHOD("update_one", "collection", "query", "update"), &MongoClient::update_one);
    ClassDB::bind_method(D_METHOD("delete_one", "collection", "query"), &MongoClient::delete_one);
    ClassDB::bind_method(D_METHOD("delete_many", "collection", "query"), &MongoClient::delete_many);
    ClassDB::bind_method(D_METHOD("count_documents", "collection", "query"), &MongoClient::count_documents);

    // Utilities
    ClassDB::bind_method(D_METHOD("create_object_id"), &MongoClient::create_object_id);
    ClassDB::bind_method(D_METHOD("get_last_error"), &MongoClient::get_last_error);
}

bool MongoClient::connect(String uri, String database) {
    try {
        mongocxx::uri connection_uri(uri.utf8().get_data());
        mongocxx::options::client client_opts;
        // client_opts.auto_ping_enabled(true); // Not available in this version

        client = std::make_unique<mongocxx::client>(connection_uri, client_opts);
        db_name = database.utf8().get_data();
        connected = true;
        last_error = "";

        return true;
    } catch (const std::exception& e) {
        last_error = e.what();
        connected = false;
        return false;
    }
}

bool MongoClient::is_connected() {
    return connected && client != nullptr;
}

void MongoClient::disconnect() {
    if (client) {
        client.reset();
    }
    connected = false;
}

Dictionary MongoClient::find_one(String collection, Dictionary query) {
    Dictionary result_dict;
    result_dict["success"] = false;

    if (!is_connected()) {
        result_dict["error"] = "Not connected to database";
        return result_dict;
    }

    try {
        auto db = (*client)[db_name];
        auto coll = db[collection.utf8().get_data()];

        // Build query BSON
        auto query_doc = dict_to_bson(query);
        auto doc = coll.find_one(query_doc.view());

        if (doc) {
            std::string json = bsoncxx::to_json(doc->view());
            result_dict["data"] = String(json.c_str());
            result_dict["success"] = true;
        } else {
            result_dict["data"] = "";
            result_dict["success"] = true;
        }
    } catch (const std::exception& e) {
        last_error = e.what();
        result_dict["error"] = String(e.what());
        result_dict["success"] = false;
    }

    return result_dict;
}

Array MongoClient::find_many(String collection, Dictionary query, int32_t limit) {
    Array result_array;

    if (!is_connected()) {
        return result_array;
    }

    try {
        auto db = (*client)[db_name];
        auto coll = db[collection.utf8().get_data()];

        auto query_doc = dict_to_bson(query);
        mongocxx::options::find opts;
        if (limit > 0) {
            opts.limit(limit);
        }
        auto cursor = coll.find(query_doc.view(), opts);

        for (auto&& doc : cursor) {
            std::string json = bsoncxx::to_json(doc);
            result_array.append(String(json.c_str()));
        }
    } catch (const std::exception& e) {
        last_error = e.what();
    }

    return result_array;
}

bool MongoClient::insert_one(String collection, Dictionary document) {
    if (!is_connected()) {
        last_error = "Not connected to database";
        return false;
    }

    try {
        auto db = (*client)[db_name];
        auto coll = db[collection.utf8().get_data()];

        auto doc = dict_to_bson(document);
        auto result = coll.insert_one(doc.view());

        return result.has_value();
    } catch (const std::exception& e) {
        last_error = e.what();
        return false;
    }
}

Array MongoClient::insert_many(String collection, Array documents) {
    Array result_array;

    if (!is_connected()) {
        return result_array;
    }

    try {
        auto db = (*client)[db_name];
        auto coll = db[collection.utf8().get_data()];

        std::vector<bsoncxx::document::value> docs;

        for (int i = 0; i < documents.size(); i++) {
            Dictionary doc_dict = documents[i];
            docs.push_back(dict_to_bson(doc_dict));
        }

        auto result = coll.insert_many(docs);

        if (result) {
            for (auto& oid : result->inserted_ids()) {
                std::string oid_str = oid.second.get_oid().value.to_string();
                result_array.append(String(oid_str.c_str()));
            }
        }
    } catch (const std::exception& e) {
        last_error = e.what();
    }

    return result_array;
}

bool MongoClient::update_one(String collection, Dictionary query, Dictionary update) {
    if (!is_connected()) {
        last_error = "Not connected to database";
        return false;
    }

    try {
        auto db = (*client)[db_name];
        auto coll = db[collection.utf8().get_data()];

        auto query_doc = dict_to_bson(query);
        auto update_doc = dict_to_bson(update);

        auto result = coll.update_one(query_doc.view(), update_doc.view());

        return result.has_value();
    } catch (const std::exception& e) {
        last_error = e.what();
        return false;
    }
}

bool MongoClient::delete_one(String collection, Dictionary query) {
    if (!is_connected()) {
        last_error = "Not connected to database";
        return false;
    }

    try {
        auto db = (*client)[db_name];
        auto coll = db[collection.utf8().get_data()];

        auto query_doc = dict_to_bson(query);
        auto result = coll.delete_one(query_doc.view());

        return result.has_value() && result->deleted_count() > 0;
    } catch (const std::exception& e) {
        last_error = e.what();
        return false;
    }
}

int64_t MongoClient::delete_many(String collection, Dictionary query) {
    if (!is_connected()) {
        last_error = "Not connected to database";
        return 0;
    }

    try {
        auto db = (*client)[db_name];
        auto coll = db[collection.utf8().get_data()];

        auto query_doc = dict_to_bson(query);
        auto result = coll.delete_many(query_doc.view());

        return result.has_value() ? result->deleted_count() : 0;
    } catch (const std::exception& e) {
        last_error = e.what();
        return 0;
    }
}

int64_t MongoClient::count_documents(String collection, Dictionary query) {
    if (!is_connected()) {
        last_error = "Not connected to database";
        return 0;
    }

    try {
        auto db = (*client)[db_name];
        auto coll = db[collection.utf8().get_data()];

        auto query_doc = dict_to_bson(query);
        auto count = coll.count_documents(query_doc.view());

        return count;
    } catch (const std::exception& e) {
        last_error = e.what();
        return 0;
    }
}

Dictionary MongoClient::create_object_id() {
    Dictionary result;
    try {
        bsoncxx::oid oid{};
        std::string oid_str = oid.to_string();
        result["oid"] = String(oid_str.c_str());
        result["success"] = true;
    } catch (const std::exception& e) {
        result["success"] = false;
        result["error"] = String(e.what());
    }
    return result;
}

String MongoClient::get_last_error() {
    return String(last_error.c_str());
}

bsoncxx::document::value MongoClient::dict_to_bson(const Dictionary& dict) {
    bsoncxx::builder::basic::document builder{};
    for (int i = 0; i < dict.size(); ++i) {
        Variant key = dict.keys()[i];
        Variant value = dict.values()[i];
        String k = key;
        std::string key_str = k.utf8().get_data();
        switch (value.get_type()) {
            case Variant::NIL:
                builder.append(kvp(key_str, bsoncxx::types::b_null{}));
                break;
            case Variant::BOOL:
                builder.append(kvp(key_str, bool(value)));
                break;
            case Variant::INT:
                builder.append(kvp(key_str, int64_t(value)));
                break;
            case Variant::FLOAT:
                builder.append(kvp(key_str, double(value)));
                break;
            case Variant::STRING:
                builder.append(kvp(key_str, String(value).utf8().get_data()));
                break;
            case Variant::DICTIONARY:
                builder.append(kvp(key_str, dict_to_bson(Dictionary(value))));
                break;
            case Variant::ARRAY:
                builder.append(kvp(key_str, array_to_bson(Array(value))));
                break;
            default:
                builder.append(kvp(key_str, String(value).utf8().get_data()));
                break;
        }
    }
    return builder.extract();
}

bsoncxx::array::value MongoClient::array_to_bson(const Array& arr) {
    bsoncxx::builder::basic::array builder{};
    for (int i = 0; i < arr.size(); ++i) {
        Variant value = arr[i];
        switch (value.get_type()) {
            case Variant::NIL:
                builder.append(bsoncxx::types::b_null{});
                break;
            case Variant::BOOL:
                builder.append(bool(value));
                break;
            case Variant::INT:
                builder.append(int64_t(value));
                break;
            case Variant::FLOAT:
                builder.append(double(value));
                break;
            case Variant::STRING:
                builder.append(String(value).utf8().get_data());
                break;
            case Variant::DICTIONARY:
                builder.append(dict_to_bson(Dictionary(value)));
                break;
            case Variant::ARRAY:
                builder.append(array_to_bson(Array(value)));
                break;
            default:
                builder.append(String(value).utf8().get_data());
                break;
        }
    }
    return builder.extract();
}

Dictionary MongoClient::bson_to_dict(const bsoncxx::document::view& view) {
    Dictionary result;
    for (auto&& element : view) {
        std::string key = std::string(element.key());
        bsoncxx::types::bson_value::view val = element.get_value();
        switch (val.type()) {
            case bsoncxx::type::k_null:
                result[String(key.c_str())] = Variant();
                break;
            case bsoncxx::type::k_bool:
                result[String(key.c_str())] = val.get_bool().value;
                break;
            case bsoncxx::type::k_int32:
                result[String(key.c_str())] = val.get_int32().value;
                break;
            case bsoncxx::type::k_int64:
                result[String(key.c_str())] = val.get_int64().value;
                break;
            case bsoncxx::type::k_double:
                result[String(key.c_str())] = val.get_double().value;
                break;
            case bsoncxx::type::k_string:
                result[String(key.c_str())] = String(std::string(val.get_string().value).c_str());
                break;
            case bsoncxx::type::k_document:
                result[String(key.c_str())] = bson_to_dict(val.get_document().value);
                break;
            case bsoncxx::type::k_array:
                // For simplicity, return as JSON
                result[String(key.c_str())] = String(bsoncxx::to_json(val.get_array().value).c_str());
                break;
            case bsoncxx::type::k_oid:
                result[String(key.c_str())] = String(val.get_oid().value.to_string().c_str());
                break;
            default:
                result[String(key.c_str())] = String("unknown type");
                break;
        }
    }
    return result;
}
