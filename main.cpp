#include "crow.h"
#include <iostream>
#include <string>
#include <vector>
#include <cmath>
#include <algorithm>
#include <map>

using namespace std;
const int VOCAB_SIZE = 12;

struct JobRole {
    string name;
    vector<double> tfidf_vector; 
};
const vector<JobRole> job_profiles = {
    {"Data Scientist",     {0.9, 0.7, 0.9, 0.8, 0.1, 0.0, 0.3, 0.2, 0.0, 0.1, 0.0, 0.0}},
    {"DevOps Engineer",    {0.4, 0.2, 0.0, 0.0, 0.9, 0.9, 0.9, 0.9, 0.0, 0.3, 0.0, 0.0}},
    {"Backend Developer",  {0.8, 0.8, 0.2, 0.2, 0.5, 0.4, 0.4, 0.3, 0.9, 0.8, 0.0, 0.0}},
    {"Frontend Developer", {0.0, 0.0, 0.0, 0.1, 0.1, 0.0, 0.2, 0.1, 0.0, 0.6, 0.9, 0.9}},
    {"Fullstack Engineer", {0.6, 0.7, 0.1, 0.1, 0.4, 0.4, 0.5, 0.3, 0.7, 0.8, 0.8, 0.8}},
    {"Cloud Architect",    {0.2, 0.3, 0.1, 0.0, 0.9, 0.7, 0.9, 0.6, 0.1, 0.4, 0.0, 0.0}}
};

struct RecommendationResult {
    string role_name;
    double similarity_score;
};

bool compareRecommendations(const RecommendationResult &a, const RecommendationResult &b) {
    return a.similarity_score > b.similarity_score;
}

double calculateCosineSimilarity(const vector<double> &v1, const vector<double> &v2) {
    double dot_product = 0.0;
    double denom_v1 = 0.0;
    double denom_v2 = 0.0;

    for (int i = 0; i < VOCAB_SIZE; i++) {
        dot_product += v1[i] * v2[i];
        denom_v1 += v1[i] * v1[i];
        denom_v2 += v2[i] * v2[i];
    }

    if (denom_v1 == 0.0 || denom_v2 == 0.0) return 0.0;
    return dot_product / (sqrt(denom_v1) * sqrt(denom_v2));
}

int main() {
    crow::SimpleApp app;

    CROW_ROUTE(app, "/")([](){
        auto page = crow::mustache::load("index.html");
        return page.render();
    });

    CROW_ROUTE(app, "/recommend")([](const crow::request& req){
        auto s1 = req.url_params.get("skill1");
        auto s2 = req.url_params.get("skill2");
        auto s3 = req.url_params.get("skill3");

        if (!s1 || !s2 || !s3) {
            crow::response res("Error: Explicit preference choices missing.");
            res.set_header("Access-Control-Allow-Origin", "*");
            return res;
        }

        vector<double> user_vector(VOCAB_SIZE, 0.0);

        vector<string> inputs = {string(s1), string(s2), string(s3)};
        for (const string& skill : inputs) {
            if (skill == "python") user_vector[0] = 1.0;
            else if (skill == "sql") user_vector[1] = 1.0;
            else if (skill == "ml") user_vector[2] = 1.0;
            else if (skill == "analysis") user_vector[3] = 1.0;
            else if (skill == "aws") user_vector[4] = 1.0;
            else if (skill == "docker") user_vector[5] = 1.0;
            else if (skill == "cloud") user_vector[6] = 1.0;
            else if (skill == "automation") user_vector[7] = 1.0;
            else if (skill == "java") user_vector[8] = 1.0;
            else if (skill == "apis") user_vector[9] = 1.0;
            else if (skill == "htmlcss") user_vector[10] = 1.0;
            else if (skill == "javascript") user_vector[11] = 1.0;
        }

        vector<RecommendationResult> dynamic_rankings;
        for (const auto& job : job_profiles) {
            double score = calculateCosineSimilarity(user_vector, job.tfidf_vector);
            dynamic_rankings.push_back({job.name, score});
        }

        sort(dynamic_rankings.begin(), dynamic_rankings.end(), compareRecommendations);

        string output_payload = "";
        for (int i = 0; i < 3; i++) {
            int percentage_match = round(dynamic_rankings[i].similarity_score * 100);
            output_payload += dynamic_rankings[i].role_name + ":" + to_string(percentage_match) + "%";
            if (i < 2) output_payload += ",";
        }

        crow::response res(output_payload);
        res.set_header("Access-Control-Allow-Origin", "*");
        return res;
    });

    char* port = getenv("PORT");
    uint16_t app_port = port ? (uint16_t)stoi(port) : 18080;
    app.bindaddr("0.0.0.0").port(app_port).multithreaded().run();
    return 0;
}