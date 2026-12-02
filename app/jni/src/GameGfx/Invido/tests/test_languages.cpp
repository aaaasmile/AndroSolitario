#include <cassert>
#include <string>

#include "Languages.h"

void testInvidoTranslations() {
    const Languages::eStringID invidoStringIds[] = {
        Languages::ID_S_PATA,
        Languages::ID_S_CANELA,
        Languages::ID_S_BT_AMONTE,
        Languages::ID_S_BT_INVIDO,
        Languages::ID_S_BT_TRASMAS,
        Languages::ID_S_BT_TRASMASNOEF,
        Languages::ID_S_BT_FUERAJEUQ,
        Languages::ID_S_BT_PARTIDA,
        Languages::ID_S_BT_VABENE,
        Languages::ID_S_BT_VADOVIA,
        Languages::ID_S_BT_CHIAMADIPIU,
        Languages::ID_S_BT_NO,
        Languages::ID_S_BT_GIOCA,
        Languages::ID_S_BT_VADODENTRO,
        Languages::ID_S_BT_CHIAMA_BORTOLO,
        Languages::ID_S_AMONTE,
        Languages::ID_S_INVIDO,
        Languages::ID_S_TRASMAS,
        Languages::ID_S_TRASMASNOEF,
        Languages::ID_S_FUERAJEUQ,
        Languages::ID_S_PARTIDA,
        Languages::ID_S_VABENE,
        Languages::ID_S_VADOVIA,
        Languages::ID_S_CHIAMADIPIU,
        Languages::ID_S_NO,
        Languages::ID_S_GIOCA,
        Languages::ID_S_VADODENTRO,
    };
    const Languages::eLangId languageIds[] = {
        Languages::LANG_ITA,
        Languages::LANG_DIAL_BREDA,
        Languages::LANG_ENG,
    };

    Languages languages;
    for (Languages::eLangId languageId : languageIds) {
        languages.SetLang(languageId);
        for (Languages::eStringID captionId : invidoStringIds) {
            const std::string caption = languages.GetStringId(captionId);
            assert(!caption.empty());
            assert(caption != "No Translation!");
        }
    }
}
