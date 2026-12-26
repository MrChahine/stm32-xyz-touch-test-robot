*** Settings ***
Documentation     Tests zones tactiles avec bras robotique et fichier JSON des zones (UI de sélection)
Library           Collections
Library           OperatingSystem
Library           String
Library           Dialogs
Library           Process
Library           robot_for_stm32.STM32CubeProgrammer
Library           robot_for_stm32.Config_Management

# 1) D'abord l'UI (choix X/Y init + zones)
Suite Setup       Configure Run With UI
# 2) Pour chaque test: flash + reset + ouverture UART
Test Setup        Open Connections
Test Teardown     Close Connections


*** Variables ***
${ROBOT_PORT}        COM21
${ROBOT_BAUDRATE}    115200

${MAP_FILE}          ${CURDIR}/target/Project.map
${UTIL_PATH}         ${CURDIR}/parse_ts_state.py

${ZONES_JSON}        ${CURDIR}/stm32u5a9j_dk_round.json

${TEMP_X}            temp_x.bin
${TEMP_Y}            temp_y.bin

# Point initial robot -> 1ère zone (depuis HOME)
${TS_ROBOT_X}        50
${TS_ROBOT_Y}        50


*** Test Cases ***
Run Selected Zones Path
    [Documentation]    HOME -> 1ère zone (X/Y init) -> zones suivantes par deltas -> HOME, recap zones OK.
    ${x_addr}    ${y_addr}=    Get Touchscreen Addresses
    Run Zones Path Using Sequence    ${x_addr}    ${y_addr}


*** Keywords ***
Open Connections
    [Documentation]    Prepare la cible et le robot avant chaque test:
    ...                config + Attach + Download + Reset Target + open UART (à chaque test).

    Add Config Files    ${CURDIR}${/}test_config.ini

    ${app}=    Get Config Or Error    project    binary    (missing key in config file)
    Log To Console    Binaire a flasher: ${app}

    Attach

    Log To Console    Flash du firmware sur la carte...
    Download    ${app}
    Reset Target
    Sleep    3s
    Log To Console    Flash termine, cible reset.

    ${ok}=    Evaluate    __import__('uart_echo_client').open_robot(port='${ROBOT_PORT}', baudrate=${ROBOT_BAUDRATE})
    Log To Console    Robot opened: ${ok}


Close Connections
    [Documentation]    Ferme proprement l’UART robot.
    Evaluate    __import__('uart_echo_client').close_robot()
    Log To Console    Robot closed.


Ensure App Home Screen
    [Documentation]    Ramene la GUI de la carte sur l’ecran d’accueil (RESET du firmware cible, pas du robot).
    Reset Target
    Sleep    3s


Send Robot Command
    [Arguments]    ${command}
    [Documentation]    Envoie une commande unique (H, X 50, Y 50, ZC, XP, etc.) au robot.
    Log To Console    >> CMD robot: ${command}
    ${reply}=    Evaluate    __import__('uart_echo_client').send_robot_line("${command}")
    Log To Console    ${reply}


Tap Touchscreen Once
    [Documentation]    Effectue un tap ZC a la position courante.
    Send Robot Command    ZC


Get Touchscreen Addresses
    [Documentation]    Lit le .map et retourne les adresses memoire X et Y du touchscreen.

    ${x_addr}=    Evaluate    __import__('robot_for_stm32.utils.mapfiles', fromlist=['path2mapfile']).path2mapfile(__import__('pathlib').Path(r'${MAP_FILE}'))['x'].address
    ${y_addr}=    Evaluate    __import__('robot_for_stm32.utils.mapfiles', fromlist=['path2mapfile']).path2mapfile(__import__('pathlib').Path(r'${MAP_FILE}'))['y'].address

    Log To Console    Adresse TS X: ${x_addr}
    Log To Console    Adresse TS Y: ${y_addr}

    RETURN    ${x_addr}    ${y_addr}


Read Touchscreen Once
    [Arguments]    ${x_addr}    ${y_addr}
    [Documentation]    Lit une fois les coordonnees X/Y du touchscreen en RAM et les convertit en entiers
    ...                (via des fichiers temporaires decodes par parse_ts_state.py).

    ${x_bytes}=    Read Memory    ${x_addr}    2
    ${y_bytes}=    Read Memory    ${y_addr}    2

    Create Binary File    ${TEMP_X}    ${x_bytes}
    Create Binary File    ${TEMP_Y}    ${y_bytes}

    ${result_x}=    Run Process    python    ${UTIL_PATH}    ${TEMP_X}    2
    ${result_y}=    Run Process    python    ${UTIL_PATH}    ${TEMP_Y}    2

    ${x_lines}=    Split To Lines    ${result_x.stdout}
    ${X}=          Convert To Integer    ${x_lines}[0]

    ${y_lines}=    Split To Lines    ${result_y.stdout}
    ${Y}=          Convert To Integer    ${y_lines}[0]

    Log To Console    Lecture TS: X=${X}, Y=${Y}

    Remove File    ${TEMP_X}
    Remove File    ${TEMP_Y}

    RETURN    ${X}    ${Y}


Load Zones Config
    [Documentation]    Charge le JSON des zones et retourne :
    ...    1) un dict zones_mm_center[name] = [cx_mm, cy_mm]
    ...    2) un dict zones_px[name] = [xmin_px, xmax_px, ymin_px, ymax_px]

    ${zones_mm_center}    ${zones_px}=    Evaluate    (lambda data: ( {name: [ (z["xmin"] + z["xmax"]) / 2.0, (z["ymin"] + z["ymax"]) / 2.0 ] for name, z in data["zones_mm"].items()}, {name: [ int(round(z["xmin"] / data["screen"]["scale_mm_per_px"])), int(round(z["xmax"] / data["screen"]["scale_mm_per_px"])), int(round(z["ymin"] / data["screen"]["scale_mm_per_px"])), int(round(z["ymax"] / data["screen"]["scale_mm_per_px"])) ] for name, z in data["zones_mm"].items()} ))(__import__("json").load(open(r"${ZONES_JSON}","r")))

    Log To Console    Zones chargees depuis JSON (OK)
    RETURN    ${zones_mm_center}    ${zones_px}


Configure Run With UI
    [Documentation]    UI de configuration : X/Y init et sélection des zones à tester.
    ...                Ne touche PAS au ST-LINK, uniquement JSON + Dialogs.

    ${zones_mm_center}    ${zones_px}=    Load Zones Config

    @{ALL_ZONES}=    Evaluate    list(${zones_mm_center}.keys())
    Log To Console    Zones detectees dans le JSON: ${ALL_ZONES}

    ${init_x}=    Get Value From User    Initial X (mm) depuis HOME vers la 1ère zone    ${TS_ROBOT_X}
    ${init_y}=    Get Value From User    Initial Y (mm) depuis HOME vers la 1ère zone    ${TS_ROBOT_Y}
    ${TS_X_INT}=  Convert To Integer    ${init_x}
    ${TS_Y_INT}=  Convert To Integer    ${init_y}

    Set Suite Variable    ${TS_ROBOT_X}    ${TS_X_INT}
    Set Suite Variable    ${TS_ROBOT_Y}    ${TS_Y_INT}

    @{SELECTED_ZONES}=    Get Selections From User    Sélectionner les zones à tester (ordre de la liste)    @{ALL_ZONES}
    Log To Console    Zones selectionnees: ${SELECTED_ZONES}

    ${count}=    Get Length    ${SELECTED_ZONES}
    Run Keyword If    ${count} == 0    Fail    Aucune zone sélectionnée dans l'UI.

    ${has_ts}=    Run Keyword And Return Status    Remove Values From List    ${SELECTED_ZONES}    TouchScreen
    Run Keyword If    ${has_ts}    Insert Into List    ${SELECTED_ZONES}    0    TouchScreen

    Log To Console    Sequence finale utilisee: ${SELECTED_ZONES}

    Set Suite Variable    @{ZONES_SEQUENCE}    @{SELECTED_ZONES}
    Set Suite Variable    ${ZONES_MM_CENTER}    ${zones_mm_center}
    Set Suite Variable    ${ZONES_PX}          ${zones_px}


Compute Delta Between Zones
    [Arguments]    ${from_zone}    ${to_zone}    ${zones_mm_center}
    [Documentation]    Calcule le deplacement (dx, dy) en mm entre deux zones en coordonnees mm.

    ${from_center}=    Get From Dictionary    ${zones_mm_center}    ${from_zone}
    ${from_cx}=        Get From List    ${from_center}    0
    ${from_cy}=        Get From List    ${from_center}    1

    ${to_center}=      Get From Dictionary    ${zones_mm_center}    ${to_zone}
    ${to_cx}=          Get From List    ${to_center}    0
    ${to_cy}=          Get From List    ${to_center}    1

    ${dx_f}=           Evaluate    ${to_cx} - ${from_cx}
    ${dy_f}=           Evaluate    ${to_cy} - ${from_cy}
    ${dx}=             Evaluate    int(round(${dx_f}))
    ${dy}=             Evaluate    int(round(${dy_f}))

    RETURN    ${dx}    ${dy}


Tap Zone Using Robot XY And Validate
    [Arguments]    ${zone_name}    ${dx_mm}    ${dy_mm}    ${x_addr}    ${y_addr}    ${zones_px}
    [Documentation]    Reset l'appli, déplace le robot RELATIVEMENT de (dx_mm, dy_mm),
    ...                tape, lit TS et vérifie que (X,Y) est dans la zone.
    ...                Si OK, ajoute la zone au recap global.

    # 0) RESET de la GUI AVANT CHAQUE ZONE
    Ensure App Home Screen

    # 1) Mouvement relatif depuis la position ACTUELLE
    Send Robot Command    X ${dx_mm} Y ${dy_mm}
    Sleep    0.2s


    # 2) Tap
    Tap Touchscreen Once
    Sleep    0.8s

    # 3) Lecture coords TS
    ${X}    ${Y}=    Read Touchscreen Once    ${x_addr}    ${y_addr}

    # 4) Bounding box de la zone
    ${zone_box}=    Get From Dictionary    ${zones_px}    ${zone_name}
    ${xmin}=        Get From List    ${zone_box}    0
    ${xmax}=        Get From List    ${zone_box}    1
    ${ymin}=        Get From List    ${zone_box}    2
    ${ymax}=        Get From List    ${zone_box}    3

    ${ok}=    Evaluate    ${X} >= ${xmin} and ${X} <= ${xmax} and ${Y} >= ${ymin} and ${Y} <= ${ymax}
    Log To Console    Zone ${zone_name}: TS X=${X}, Y=${Y}, box=[${xmin},${xmax},${ymin},${ymax}], ok=${ok}

    Run Keyword If    not ${ok}    Fail    Touch hors zone ${zone_name} (X=${X}, Y=${Y})

    # 5) Ajout dans la liste de recap (LISTE SCALAIRE)
    Append To List    ${VALIDATED_ZONES}    ${zone_name}


Run Zones Path Using Sequence
    [Arguments]    ${x_addr}    ${y_addr}
    [Documentation]    HOME -> 1ère zone (X/Y init) -> deltas -> HOME + recap.

    # Créer la liste de recap et la rendre visible partout (scalaire)
    ${VALIDATED_ZONES}=    Create List
    Set Suite Variable    ${VALIDATED_ZONES}

    ${zones_len}=    Get Length    ${ZONES_SEQUENCE}
    Run Keyword If    ${zones_len} == 0    Fail    Aucune zone dans ZONES_SEQUENCE (UI non configuree ?)

    # Première zone (TouchScreen si présente)
    ${first_zone}=    Get From List    ${ZONES_SEQUENCE}    0
    Log To Console    Première zone = ${first_zone}, déplacement initial X=${TS_ROBOT_X}, Y=${TS_ROBOT_Y}

    # Robot en HOME une seule fois pour ce chemin
    Send Robot Command    H
    Sleep    0.5s

    # HOME -> 1ère zone via les X/Y init (commande relative)
    Tap Zone Using Robot XY And Validate
    ...    ${first_zone}
    ...    ${TS_ROBOT_X}
    ...    ${TS_ROBOT_Y}
    ...    ${x_addr}
    ...    ${y_addr}
    ...    ${ZONES_PX}

    # Enchaîner les autres zones par deltas relatifs (mm)
    ${prev_zone}=    Set Variable    ${first_zone}
    FOR    ${index}    IN RANGE    1    ${zones_len}
        ${next_zone}=    Get From List    ${ZONES_SEQUENCE}    ${index}
        Log To Console    Passage de ${prev_zone} -> ${next_zone}
        ${dx}    ${dy}=    Compute Delta Between Zones    ${prev_zone}    ${next_zone}    ${ZONES_MM_CENTER}
        Log To Console    Delta pour ${next_zone}: dx=${dx}, dy=${dy}
        Tap Zone Using Robot XY And Validate
        ...    ${next_zone}
        ...    ${dx}
        ...    ${dy}
        ...    ${x_addr}
        ...    ${y_addr}
        ...    ${ZONES_PX}
        ${prev_zone}=    Set Variable    ${next_zone}
    END

    # Retour HOME une seule fois à la fin du chemin
    Log To Console    Retour au HOME global à la fin du chemin.
    Send Robot Command    H
    Reset Target
    Sleep    0.5s

    # Recap final (log + popup UI)
    Log To Console    Recap zones validees (ordre de test): ${VALIDATED_ZONES}
    Show Zones Summary UI


Show Zones Summary UI
    [Documentation]    Affiche une popup recapitulant pour chaque zone OK / KO.
    ${summary}=    Build Zones Summary Message
    Pause Execution    ${summary}


Build Zones Summary Message
    [Documentation]    Construit un message multi-lignes pour la popup de recap.
    ${msg}=    Set Variable    Résultats des zones testées:
    FOR    ${z}    IN    @{ZONES_SEQUENCE}
        ${is_ok}=    Run Keyword And Return Status    List Should Contain Value    ${VALIDATED_ZONES}    ${z}
        IF    ${is_ok}
            ${line}=    Set Variable    - ${z}: OK
        ELSE
            ${line}=    Set Variable    - ${z}: KO
        END
        ${msg}=    Catenate    SEPARATOR=\n    ${msg}    ${line}
    END
    RETURN    ${msg}

