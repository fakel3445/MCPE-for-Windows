#include "ToolRecipes.h"
#include "Recipes.h"
#include "../ShearsItem.h"
#include "../../level/tile/Tile.h"


static RowList shapes[] = {
	Recipes::Shape(	"XXX", //
					" # ",//
					" # "),//

	Recipes::Shape(	"X",//
					"#",//
					"#"),//

	Recipes::Shape(	"XX",//
					"X#",//
					" #"),//

	Recipes::Shape(	"XX",//
					" #",//
					" #")//
};

void ToolRecipes::addRecipes( Recipes* r )
{
	int materialIds[] = {Tile::wood->id, Tile::stoneBrick->id, Item::ironIngot->id, Item::emerald->id, Item::goldIngot->id};
	const int NumMaterials = sizeof(materialIds) / sizeof(int);
	const int NumRecipes = sizeof(shapes) / sizeof(RowList);

	Item* map[NumRecipes][NumMaterials] = {
		{Item::pickAxe_wood, Item::pickAxe_stone, Item::pickAxe_iron, Item::pickAxe_emerald, Item::pickAxe_gold}, 
		{Item::shovel_wood, Item::shovel_stone, Item::shovel_iron, Item::shovel_emerald, Item::shovel_gold}, 
		{Item::hatchet_wood, Item::hatchet_stone, Item::hatchet_iron, Item::hatchet_emerald, Item::hatchet_gold}, 
		{Item::hoe_wood, Item::hoe_stone, Item::hoe_iron, Item::hoe_emerald, Item::hoe_gold}, 
	};

	//const int OVERRIDDEN_MaterialCount = 2;
	for (int m = 0; m < NumMaterials; m++) {
		int mId = materialIds[m];
		for (int t = 0; t < NumRecipes; t++) {
			Item* target = (Item*) map[t][m];

			if (mId < 256) { // Tile
				r->addShapedRecipe( ItemInstance(target), shapes[t],
					definition('#', Item::stick, 'X', Tile::tiles[mId]) );
			} else { // Item
				r->addShapedRecipe( ItemInstance(target), shapes[t],
					definition('#', Item::stick, 'X', Item::items[mId]) );
			}
		}
	}

	r->addShapedRecipe( ItemInstance(Item::bucket_empty), //
	        "# #", //
	        " # ", //

	        definition('#', Item::ironIngot));

	r->addShapedRecipe( ItemInstance(Tile::lever, 1), //
	        "X", //
	        "#", //

	        definition('X', Item::stick, '#', Tile::stoneBrick));

	r->addShapedRecipe( ItemInstance(Tile::notGate_on, 1), //
	        "X", //
	        "#", //

	        definition('#', Item::stick, 'X', Item::redStone));

	r->addShapedRecipe( ItemInstance(Item::diode, 1), //
	        "#X#", //
	        "III", //

	        definition('#', Tile::notGate_on, 'X', Item::redStone, 'I', Tile::rock));

	r->addShapedRecipe( ItemInstance(Tile::button, 1), //
	        "#", //

	        definition('#', Tile::rock));

	r->addShapedRecipe( ItemInstance(Tile::pressurePlate_stone, 1), //
	        "##", //

	        definition('#', Tile::rock));

	r->addShapedRecipe( ItemInstance(Tile::pressurePlate_wood, 1), //
	        "##", //

	        definition('#', Tile::wood));

	r->addShapedRecipe( ItemInstance(Tile::rail, 16), //
	        "X X", //
	        "X#X", //
	        "X X", //

	        definition('X', Item::ironIngot, '#', Item::stick));

	// powered rail: 6 gold ingots + stick + redstone -> 6
	r->addShapedRecipe( ItemInstance(Tile::goldenRail, 6), //
	        "X X", //
	        "X#X", //
	        "XRX", //

	        definition('X', Item::goldIngot, '#', Item::stick, 'R', Item::redStone));

	// detector rail: 6 iron ingots + stone pressure plate + redstone -> 6
	r->addShapedRecipe( ItemInstance(Tile::detectorRail, 6), //
	        "X X", //
	        "X#X", //
	        "XRX", //

	        definition('X', Item::ironIngot, '#', Tile::pressurePlate_stone, 'R', Item::redStone));

	r->addShapedRecipe( ItemInstance(Item::minecart, 1), //
	        "# #", //
	        "###", //

	        definition('#', Item::ironIngot));

	r->addShapedRecipe( ItemInstance(Item::minecart_chest, 1), //
	        "A", //
	        "B", //

	        definition('A', Tile::chest, 'B', Item::minecart));

	r->addShapedRecipe( ItemInstance(Item::minecart_furnace, 1), //
	        "A", //
	        "B", //

	        definition('A', Tile::furnace, 'B', Item::minecart));

	r->addShapedRecipe( ItemInstance(Tile::mobSpawner), //
	        "###", //
	        "#X#", //
	        "###", //

	        definition('#', Item::ironIngot, 'X', Item::bone));

	r->addShapedRecipe( ItemInstance(Item::shears), //
	        " #", //
	        "# ", //

	        definition('#', Item::ironIngot));

	// fishing rod: 3 sticks + 2 string
	r->addShapedRecipe( ItemInstance(Item::fishingRod, 1), //
	        "  #", //
	        " #X", //
	        "# X", //

	        definition('#', Item::stick, 'X', Item::string));
}
