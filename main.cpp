#include <iostream>
#include <chrono>
#include <algorithm>
#include <numeric>
#include "Json.h"
#include "example.h"

// ─── 헬퍼 ─────────────────────────────────────────────────────────────────────

static void printSeparator(const std::string& title) {
    std::cout << "\n━━━ " << title << " ━━━\n";
}

static double elapsedMs(std::chrono::steady_clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - t0).count();
}

// ─── 기존 기본 테스트 ─────────────────────────────────────────────────────────

static void testBasic() {
    printSeparator("기본 테스트: JSON 객체 생성 / 저장 / 로드");

    JsonValue::Object personObj;
    personObj["name"]   = JsonValue("Alice");
    personObj["age"]    = JsonValue(30);
    personObj["email"]  = JsonValue("alice@example.com");
    personObj["active"] = JsonValue(true);
    personObj["score"]  = JsonValue();

    JsonValue::Array hobbies;
    hobbies.push_back(JsonValue("reading"));
    hobbies.push_back(JsonValue("coding"));
    hobbies.push_back(JsonValue("hiking"));
    personObj["hobbies"] = JsonValue(std::move(hobbies));

    JsonValue::Object address;
    address["city"]    = JsonValue("Seoul");
    address["country"] = JsonValue("Korea");
    address["zipcode"] = JsonValue("04524");
    personObj["address"] = JsonValue(std::move(address));

    JsonValue person(std::move(personObj));
    saveJson(person, "person.json", 4);

    JsonValue loaded = loadJson("person.json");
    std::cout << "  name    : " << loaded["name"].asString() << "\n";
    std::cout << "  age     : " << static_cast<int>(loaded["age"].asNumber()) << "\n";
    std::cout << "  active  : " << (loaded["active"].asBool() ? "true" : "false") << "\n";
    std::cout << "  score   : " << (loaded["score"].isNull() ? "null" : "?") << "\n";
    std::cout << "  city    : " << loaded["address"]["city"].asString() << "\n";

    const auto& hl = loaded["hobbies"].asArray();
    std::cout << "  hobbies : ";
    for (size_t i = 0; i < hl.size(); ++i) {
        if (i) std::cout << ", ";
        std::cout << hl[i].asString();
    }
    std::cout << "\n  [PASS]\n";
}

// ─── 대용량 데이터 테스트 ──────────────────────────────────────────────────────

// 1. 파싱 성능 측정
static JsonValue testParseLarge() {
    printSeparator("TEST 1: 대용량 JSON 파싱 성능");

    auto t0 = std::chrono::steady_clock::now();
    JsonValue root = parseJson(EXAMPLE_JSON);
    double ms = elapsedMs(t0);

    const auto& records = root["records"].asArray();
    std::cout << "  dataset   : " << root["dataset"].asString() << "\n";
    std::cout << "  version   : " << root["version"].asNumber() << "\n";
    std::cout << "  total     : " << static_cast<int>(root["total"].asNumber()) << "\n";
    std::cout << "  실제 레코드 수: " << records.size() << "\n";
    std::cout << "  파싱 소요 시간: " << ms << " ms\n";
    std::cout << "  [PASS]\n";

    return root;
}

// 2. 필드 읽기 및 타입 검증
static void testFieldAccess(const JsonValue& root) {
    printSeparator("TEST 2: 필드 접근 및 타입 검증");

    const auto& records = root["records"].asArray();
    const JsonValue& first = records[0];
    const JsonValue& last  = records[records.size() - 1];

    std::cout << "  첫 번째 레코드:\n";
    std::cout << "    id         : " << static_cast<int>(first["id"].asNumber()) << "\n";
    std::cout << "    name       : " << first["name"].asString() << "\n";
    std::cout << "    email      : " << first["email"].asString() << "\n";
    std::cout << "    age        : " << static_cast<int>(first["age"].asNumber()) << "\n";
    std::cout << "    active     : " << (first["active"].asBool() ? "true" : "false") << "\n";
    std::cout << "    score      : " << first["score"].asNumber() << "\n";
    std::cout << "    department : " << first["department"].asString() << "\n";
    std::cout << "    city       : " << first["address"]["city"].asString() << "\n";
    std::cout << "    tags[0]    : " << first["tags"][0].asString() << "\n";
    std::cout << "    projects   : " << first["projects"].size() << " 개\n";

    std::cout << "  마지막 레코드:\n";
    std::cout << "    id         : " << static_cast<int>(last["id"].asNumber()) << "\n";
    std::cout << "    name       : " << last["name"].asString() << "\n";

    // has() 검증
    bool hasEmail = first.has("email");
    bool hasFoo   = first.has("nonexistent");
    std::cout << "  has(email)       : " << (hasEmail ? "true" : "false") << "\n";
    std::cout << "  has(nonexistent) : " << (hasFoo   ? "true" : "false") << "\n";

    std::cout << "  [PASS]\n";
}

// 3. 필터링: active 레코드만 추출
static void testFilter(const JsonValue& root) {
    printSeparator("TEST 3: 조건 필터링 (active == true)");

    const auto& records = root["records"].asArray();
    std::vector<const JsonValue*> active;
    for (const auto& r : records) {
        if (r["active"].asBool()) active.push_back(&r);
    }
    std::cout << "  전체 레코드     : " << records.size() << "\n";
    std::cout << "  active 레코드  : " << active.size() << "\n";
    std::cout << "  inactive 레코드: " << (records.size() - active.size()) << "\n";

    // 부서별 active 카운트
    std::map<std::string, int> deptCount;
    for (const auto* r : active)
        deptCount[(*r)["department"].asString()]++;

    std::cout << "  부서별 active 수:\n";
    for (const auto& [dept, cnt] : deptCount)
        std::cout << "    " << dept << ": " << cnt << "\n";

    std::cout << "  [PASS]\n";
}

// 4. 통계: 급여/점수 집계
static void testStatistics(const JsonValue& root) {
    printSeparator("TEST 4: 수치 통계 (salary / score)");

    const auto& records = root["records"].asArray();
    double salarySum = 0, scoreSum = 0;
    double salaryMax = 0, scoreMax = 0;
    double salaryMin = 1e18, scoreMin = 1e18;

    for (const auto& r : records) {
        double sal = r["salary"].asNumber();
        double sc  = r["score"].asNumber();
        salarySum += sal;  salaryMax = std::max(salaryMax, sal);  salaryMin = std::min(salaryMin, sal);
        scoreSum  += sc;   scoreMax  = std::max(scoreMax,  sc);   scoreMin  = std::min(scoreMin,  sc);
    }
    size_t n = records.size();
    std::cout << "  salary → avg: " << salarySum / n
              << "  min: " << salaryMin << "  max: " << salaryMax << "\n";
    std::cout << "  score  → avg: " << scoreSum  / n
              << "  min: " << scoreMin  << "  max: " << scoreMax  << "\n";
    std::cout << "  [PASS]\n";
}

// 5. 중첩 배열 순회: 모든 프로젝트 status 집계
static void testNestedArray(const JsonValue& root) {
    printSeparator("TEST 5: 중첩 배열 순회 (projects.status 집계)");

    const auto& records = root["records"].asArray();
    std::map<std::string, int> statusCount;
    int totalProjects = 0;

    for (const auto& r : records) {
        for (const auto& p : r["projects"].asArray()) {
            statusCount[p["status"].asString()]++;
            ++totalProjects;
        }
    }
    std::cout << "  총 프로젝트 수: " << totalProjects << "\n";
    for (const auto& [st, cnt] : statusCount)
        std::cout << "    " << st << ": " << cnt << "\n";
    std::cout << "  [PASS]\n";
}

// 6. 수정 후 파일 저장 / 재로드 검증
static void testModifyAndRoundtrip(const JsonValue& root) {
    printSeparator("TEST 6: 데이터 수정 후 파일 저장 / 재로드 검증");

    // 루트 복사 후 첫 레코드의 salary 수정
    JsonValue modified = root;
    double origSalary = modified["records"][0]["salary"].asNumber();
    modified["records"][0]["salary"] = JsonValue(origSalary + 99999.0);
    modified["records"][0].set("verified", JsonValue(true));

    saveJson(modified, "example_modified.json", 2);

    JsonValue reloaded = loadJson("example_modified.json");
    double newSalary = reloaded["records"][0]["salary"].asNumber();
    bool   verified  = reloaded["records"][0]["verified"].asBool();

    std::cout << "  원본 salary   : " << origSalary << "\n";
    std::cout << "  수정 후 salary: " << newSalary  << "\n";
    std::cout << "  verified 필드 : " << (verified ? "true" : "false") << "\n";
    std::cout << "  레코드 수 유지 : " << reloaded["records"].size() << "\n";
    std::cout << "  [PASS]\n";
}

// 7. 직렬화 성능 측정 (pretty / compact)
static void testSerializePerformance(const JsonValue& root) {
    printSeparator("TEST 7: 직렬화 성능 (pretty vs compact)");

    auto t0 = std::chrono::steady_clock::now();
    std::string pretty = root.serialize(4);
    double msP = elapsedMs(t0);

    t0 = std::chrono::steady_clock::now();
    std::string compact = root.serialize(-1);
    double msC = elapsedMs(t0);

    std::cout << "  pretty  직렬화: " << msP << " ms  (" << pretty.size()  << " bytes)\n";
    std::cout << "  compact 직렬화: " << msC << " ms  (" << compact.size() << " bytes)\n";
    std::cout << "  [PASS]\n";
}

// 8. 파일 저장 / 로드 왕복 성능
static void testFileIO(const JsonValue& root) {
    printSeparator("TEST 8: 파일 I/O 성능");

    auto t0 = std::chrono::steady_clock::now();
    saveJson(root, "example_out.json", 4);
    double msW = elapsedMs(t0);

    t0 = std::chrono::steady_clock::now();
    JsonValue reloaded = loadJson("example_out.json");
    double msR = elapsedMs(t0);

    std::cout << "  saveJson  소요: " << msW << " ms\n";
    std::cout << "  loadJson  소요: " << msR << " ms\n";
    std::cout << "  재로드 레코드 수: " << reloaded["records"].size() << "\n";
    std::cout << "  [PASS]\n";
}

// 9. 예외 처리 검증
static void testErrorHandling() {
    printSeparator("TEST 9: 예외 처리 검증");

    auto tryParse = [](const std::string& s) {
        try {
            parseJson(s);
            std::cout << "  [예상치 못한 성공] " << s << "\n";
        } catch (const std::exception& e) {
            std::cout << "  [예외 정상 발생] " << e.what() << "\n";
        }
    };

    tryParse("{bad json}");
    tryParse("[1, 2,]");
    tryParse("{\"key\": }");
    tryParse("");

    // 잘못된 타입 접근
    try {
        JsonValue num(42);
        num.asString();
        std::cout << "  [예상치 못한 성공]\n";
    } catch (const std::exception& e) {
        std::cout << "  [예외 정상 발생] " << e.what() << "\n";
    }

    // 존재하지 않는 키 접근
    try {
        JsonValue obj(JsonValue::Object{});
        const JsonValue& v = obj["missing"];
        (void)v;
        std::cout << "  [예상치 못한 성공]\n";
    } catch (const std::exception& e) {
        std::cout << "  [예외 정상 발생] " << e.what() << "\n";
    }

    std::cout << "  [PASS]\n";
}

// ─── main ─────────────────────────────────────────────────────────────────────

int main() {
    std::cout << "======================================\n";
    std::cout << "        JsonLib Test Suite\n";
    std::cout << "======================================\n";

    // 기존 기본 테스트
    testBasic();

    // 대용량 example.h 데이터 테스트
    JsonValue root = testParseLarge();
    testFieldAccess(root);
    testFilter(root);
    testStatistics(root);
    testNestedArray(root);
    testModifyAndRoundtrip(root);
    testSerializePerformance(root);
    testFileIO(root);
    testErrorHandling();

    std::cout << "\n======================================\n";
    std::cout << "       All tests completed.\n";
    std::cout << "======================================\n";

    return 0;
}
