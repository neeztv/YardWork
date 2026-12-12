# Zielony Biznes — rejestr zasobów

## Zasady

Projekt wykorzystuje zasoby dołączone do Unreal Engine oraz materiały tworzone na potrzeby gry. Zewnętrzne zasoby mogą zostać dodane dopiero po zweryfikowaniu ich licencji. Nie należy publikować samodzielnych plików źródłowych zasobów Epic poza warunkami licencji.

## Zasoby prototypu 0.1

| Zasób | Źródło | Lokalizacja w projekcie | Status |
|---|---|---|---|
| SKM_Manny_Simple | Epic Games, UE 5.9 TemplateResources/High/Characters | /Game/Characters/Mannequins/Meshes/SKM_Manny_Simple | Tymczasowy model gracza |
| SKM_Quinn_Simple | Epic Games, UE 5.9 TemplateResources/High/Characters | /Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple | Zasób szablonu |
| SK_Mannequin | Epic Games, UE 5.9 TemplateResources/High/Characters | /Game/Characters/Mannequins/Meshes/SK_Mannequin | Szkielet |
| ABP_Unarmed | Epic Games, UE 5.9 TemplateResources/High/Characters | /Game/Characters/Mannequins/Anims/Unarmed/ABP_Unarmed | Animacje postaci |
| BS_Idle_Walk_Run | Epic Games, UE 5.9 TemplateResources/High/Characters | /Game/Characters/Mannequins/Anims/Unarmed/BS_Idle_Walk_Run | Przejścia ruchu |
| M_Mannequin i zależności | Epic Games, UE 5.9 TemplateResources/High/Characters | /Game/Characters/Mannequins/Materials | Materiały postaci |
| Cube | Unreal Engine Basic Shapes | /Engine/BasicShapes/Cube | Geometria prototypowa |
| Sphere | Unreal Engine Basic Shapes | /Engine/BasicShapes/Sphere | Korony drzew |
| Cylinder | Unreal Engine Basic Shapes | /Engine/BasicShapes/Cylinder | Pnie drzew |

Oficjalne warunki korzystania z silnika:
https://www.unrealengine.com/eula/unreal

## Materiały generowane przez projekt

Skrypt: `Scripts/GenerateGarden.py`

Przeznaczony katalog: `/Game/Prototype/Materials/`

- M_GardenGround — podłoże trawnika.
- M_ExteriorGround — podłoże otoczenia.
- M_FenceWood — tymczasowe drewno ogrodzenia.
- M_TreeBark — tymczasowa kora.
- M_Leaves — ciemne liście.
- M_LeavesLight — jasne liście.
- M_Paving — nawierzchnia podjazdu.
- M_Road — asfalt.
- M_GarageWall — ściany garażu.
- M_GarageRoof — dach garażu.

## Elementy przeznaczone do późniejszej podmiany

| Element | Aktualna reprezentacja | Miejsce podmiany |
|---|---|---|
| Ogrodnik | SKM_Manny_Simple | Source/GrassGame/GrassCharacter.cpp |
| Płot | Cube + M_FenceWood | Scripts/GenerateGarden.py, Plot_* |
| Drzewa | Cylinder + Sphere | Scripts/GenerateGarden.py, Drzewo_* |
| Garaż | Cube + materiały prototypowe | Scripts/GenerateGarden.py, Garaz_* |
| Droga | Cube + M_Road | Scripts/GenerateGarden.py, Droga |
| Podjazd | Cube + M_Paving | Scripts/GenerateGarden.py, Podjazd |

Docelowe modele zewnętrzne nie zostały jeszcze wybrane ani pobrane. Ich dokładne nazwy, adresy źródłowe i warunki licencji zostaną wpisane po weryfikacji.
