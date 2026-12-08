#include "kiotty_test.hpp"

#include "check.hpp"
#include "event_reader.hpp"

#include <cstring>

#define KOREAN_SUMMARY "가갥걊걯겔겹곞괃괨굍굲궗궼귡긆긫깐깵꺚꺿껤꼉꼮꽓꽸꾝꿂꿧뀌뀱끖끻날냅냪넏넴녙녾놣뇈뇭눒눷뉜늁늦닋닰댕댺덟뎄뎩돎돳되됽둢뒇뒬듑듶딛땀땥떊떯뗔뗹똞뙃뙨뚍뚲뛗뛼뜡띆띫랐략럚럿려롉롮뢓뢸룝뤂뤧륌륱릖릻맠먅먪멏면몙몾뫣묈묭뭒뭷뮜믁믦밋배뱕뱺벟별볩봎봳뵘뵽붢뷇뷬븑븶빛뺀뺥뻊뻯뼔뼹뽞뾃뾨뿍뿲쀗쀼쁡삆삫샐샵섚섿셤솉솮쇓쇸숝쉂쉧슌슱싖싻쌠썅썪쎏쎴쏙쏾쐣쑈쑭쒒쒷쓜씁씦앋앰얕얺엟옄옩왎왳욘욽웢윇윬응읶잛쟀쟥젊젯졔졹좞죃"
#define KOREAN_DESCRIPTION "갇갼걱겦곛괐굅굺궯귤긙깎꺃꺸껭꼢꽗꾌꿁꿶뀫끠낕냊냿넴녩놞뇓눈눽뉲늧닜댑덆덻뎰돥됚둏뒄뒹듮딣땘떍뗂뗷똬뙡뚖뛋뜀뜵띪랟럔렉렾롳뢨룝뤒륇를릱맦먛멐명몺뫯묤뭙뮎믃미밭뱢벗볌봁봶뵫붠뷕븊븿빴뺩뻞뼓뽈뽽뾲뿧쀜쁑삆삻샰섥셚솏쇄쇹숮쉣슘싍쌂쌷썬쎡쏖쐋쑀쑵쒪쓟씔앉앾얳엨옝왒욇욼웱윦읛자쟅쟺젯졤좙죎줃줸쥭즢짗쨌쩁쩶쪫쫠쬕쭊쭿쮴쯩찞챓첈첽쳲촧최춑췆췻츰칥캚컏켄켹콮쾣쿘퀍큂큷킬탡턖텋톀통퇪툟퉔튉튾틳패퍝펒폇폼퐱푦풛퓐픅픺"

KT_TEST(UNIT_KOREAN_01, KOREAN_SUMMARY)
{
    KT_STEP(1, KOREAN_DESCRIPTION) {
    }
}

int main() {
    check::Counter counter{};
    const char* path = "korean_text.ktev";
    kt::RunOptions options{};
    options.output_path = kt::StringView{path, std::strlen(path)};
    check::expect(counter, kt::runTests(options).value.passed_count == 1, "test passes");
    const std::vector<unsigned char> bytes = check::readFileBytes(path);
    check::EventReader reader;
    check::expect(counter, reader.feed(bytes.data(), bytes.size()), "file reads");
    const check::EventModel& model = reader.model();
    check::expect(counter, std::strlen(KOREAN_SUMMARY) == 600 && std::strlen(KOREAN_DESCRIPTION) == 600, "200 Korean characters are 600 bytes");
    check::expect(counter, model.tests.size() == 1 && model.tests[0].summary == KOREAN_SUMMARY, "summary bytes are identical");
    check::expect(counter, model.steps.size() == 1 && model.steps[0].description == KOREAN_DESCRIPTION, "description bytes are identical");
    return check::finish(counter, "korean_text_check");
}
