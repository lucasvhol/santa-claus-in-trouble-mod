#include "random/own_pieces.hpp"

namespace scit::random::own {
namespace {
constexpr const char* kFrom = "// Rewrapped: pieces of its own (written by the mod, taken out again when it is removed)";
constexpr const char* kTo = "// Rewrapped: end";
}

// Class and settings as the game's pieces of the same kind have them: Pricks_Death (212) for the stakes, Mover (232) for the trunks.
const char* const kElements = R"(
Element (430, "Mountain_Large", Decoration)
{
	Resource "sc_mountain_a.crf"
	Scaling 1.0
	NoCameraCollision
}
Element (431, "Mountain_Small", Decoration)
{
	Resource "sc_mountain_b.crf"
	Scaling 1.0
	NoCameraCollision
}
Element (432, "Bauble_Deco_Red", Decoration)
{
	Resource "sc_float_a.crf"
	Scaling 1.0
	NoCameraCollision
}
Element (433, "Bauble_Deco_Gold", Decoration)
{
	Resource "sc_float_b.crf"
	Scaling 1.0
	NoCameraCollision
}
Element (434, "Bauble_Deco_Blue", Decoration)
{
	Resource "sc_float_c.crf"
	Scaling 1.0
	NoCameraCollision
}
Element (435, "Airship_Deco", Decoration)
{
	Resource "sc_airship.crf"
	Scaling 1.0
	NoCameraCollision
}
Element (440, "Candy_Prick_A", Enemy)
{
	Resource "sc_stakes_a.crf"
	Radius 1.6 0
	Scaling 1.0
	NoCameraCollision
	NoRotation
	NoShadow
}
Element (441, "Candy_Prick_B", Enemy)
{
	Resource "sc_stakes_b.crf"
	Radius 1.6 0
	Scaling 1.0
	NoCameraCollision
	NoRotation
	NoShadow
}
Element (442, "Candy_Prick_Rising", EnemyElevator)
{
	Resource "sc_stakes_c.crf"
	Radius 1.6 0
	Scaling 1.0
	Speed 4.0
	NoCameraCollision
	NoRotation
	NoShadow
}
Element (443, "Candy_Cane_Big", Decoration)
{
	Resource "sc_cane.crf"
	Scaling 1.0
	NoCameraCollision
}
Element (444, "Candy_Cane", Decoration)
{
	Resource "sc_cane.crf"
	Scaling 0.5
	NoCameraCollision
}
Element (445, "Rising_Trunk", Mover)
{
	Resource "sc_trunk.crf"
	Radius 2.1 0
	Scaling 1.0
	Speed 3.3
	Physic "SC_Trunk"
	NoCameraCollision
	ShadowCaster
	NoRotation
}
Element (446, "Rising_Trunk_Big", Mover)
{
	Resource "sc_trunk.crf"
	Radius 3.15 0
	Scaling 1.5
	Speed 3.3
	Physic "SC_Trunk_Big"
	NoCameraCollision
	ShadowCaster
	NoRotation
}
Element (447, "Candy_Cane_Tall_Big", Decoration)
{
	Resource "sc_cane_tall.crf"
	Scaling 1.0
	NoCameraCollision
}
Element (448, "Candy_Cane_Tall", Decoration)
{
	Resource "sc_cane_tall.crf"
	Scaling 0.5
	NoCameraCollision
}
Element (449, "Cut_Trunk", Decoration)
{
	Resource "sc_trunk.crf"
	Scaling 1.0
	NoCameraCollision
}
Element (450, "Cut_Trunk_Big", Decoration)
{
	Resource "sc_trunk.crf"
	Scaling 1.5
	NoCameraCollision
}
Element (451, "Fir_Bauble_Red", Decoration)
{
	Resource "sc_bauble_a.crf"
	Scaling 1.0
	NoCameraCollision
	NoShadow
}
Element (452, "Fir_Bauble_Gold", Decoration)
{
	Resource "sc_bauble_b.crf"
	Scaling 1.0
	NoCameraCollision
	NoShadow
}
Element (453, "Fir_Bauble_Blue", Decoration)
{
	Resource "sc_bauble_c.crf"
	Scaling 1.0
	NoCameraCollision
	NoShadow
}
Element (454, "Fir_Light", Decoration)
{
	Resource "sc_light.crf"
	Scaling 1.0
	NoCameraCollision
	NoShadow
}
Element (455, "Fir_Star", Decoration)
{
	Resource "sc_star.crf"
	Scaling 1.0
	NoCameraCollision
	NoShadow
}
Element (456, "Fir_Tier_Giant", Decoration)
{
	Resource "deco_fir_tree.crf"
	Scaling 22.1
	NoCameraCollision
}
Element (457, "Fir_Tier_Big", Decoration)
{
	Resource "deco_fir_tree.crf"
	Scaling 11.26
	NoCameraCollision
}
Element (458, "Fir_Tier_Small", Decoration)
{
	Resource "deco_fir_tree.crf"
	Scaling 7.5
	NoCameraCollision
}
Element (459, "Fir_Tier_Top", Decoration)
{
	Resource "deco_fir_tree.crf"
	Scaling 5.65
	NoCameraCollision
}
Element (460, "Toadstool", Jumper)
{
	Resource "sc_toadstool.crf"
	Radius 1.7 0
	Scaling 1.0
	Speed 1.5
	Misc 0 12
	Effect Steady "jumper_air_02.fxt"
	Effect Triggered "jumper_air_action_02.fxt"
	Sound Steady "Jumper_Idle" -1
	Physic "SC_Pad"
}
Element (461, "Toadstool_Tall", Jumper)
{
	Resource "sc_toadstool_tall.crf"
	Radius 1.7 0
	Scaling 1.0
	Speed 1.5
	Misc 0 12
	Effect Steady "jumper_air_02.fxt"
	Effect Triggered "jumper_air_action_02.fxt"
	Sound Steady "Jumper_Idle" -1
	Physic "SC_Pad"
}
Element (462, "Toadstool_High", Jumper)
{
	Resource "sc_toadstool_high.crf"
	Radius 1.7 0
	Scaling 1.0
	Speed 1.5
	Misc 0 18
	Effect Steady "jumper_air_02.fxt"
	Effect Triggered "jumper_air_action_02.fxt"
	Sound Steady "Jumper_Idle" -1
	Physic "SC_Pad"
}
Element (463, "Toadstools_Small", Decoration)
{
	Resource "sc_toadstools.crf"
	Scaling 1.0
	NoCameraCollision
}
Element (464, "Rising_Plank", Mover)
{
	Resource "sc_plank.crf"
	Radius 1.5 0
	Scaling 1.0
	Speed 3.3
	Physic "SC_Plank"
	NoCameraCollision
	ShadowCaster
	NoRotation
}
Element (465, "Bauble_Float_Red", Mover)
{
	Resource "sc_float_a.crf"
	Radius 2.1 0
	Scaling 1.0
	Speed 3.3
	Physic "SC_Float"
	NoCameraCollision
	ShadowCaster
	NoRotation
}
Element (466, "Bauble_Float_Gold", Mover)
{
	Resource "sc_float_b.crf"
	Radius 2.1 0
	Scaling 1.0
	Speed 3.3
	Physic "SC_Float"
	NoCameraCollision
	ShadowCaster
	NoRotation
}
Element (467, "Bauble_Float_Blue", Mover)
{
	Resource "sc_float_c.crf"
	Radius 2.1 0
	Scaling 1.0
	Speed 3.3
	Physic "SC_Float"
	NoCameraCollision
	ShadowCaster
	NoRotation
}
Element (468, "Ice_Floe", Mover)
{
	Resource "sc_floe.crf"
	Radius 2.1 0
	Scaling 1.0
	Speed 3.3
	Physic "SC_Float"
	NoCameraCollision
	ShadowCaster
	NoRotation
}
Element (469, "Ice_Floe_Big", Mover)
{
	Resource "sc_floe.crf"
	Radius 3.15 0
	Scaling 1.5
	Speed 3.3
	Physic "SC_Float_Big"
	NoCameraCollision
	ShadowCaster
	NoRotation
}
Element (470, "Rolling_Log", EnemyWaylist)
{
	Resource "sc_log.crf"
	Radius 1.4 0
	Scaling 1.0
	Speed 5.0
	Animation Walk "sc_log_roll.caf" 1.28
	RimLight 0.5 1.0		0.2 0.23 0.30
}
Element (471, "Rolling_Log_Big", EnemyWaylist)
{
	Resource "sc_log_big.crf"
	Radius 2.1 0
	Scaling 1.0
	Speed 6.0
	Animation Walk "sc_log_big_roll.caf" 0.91
	RimLight 0.5 1.0		0.2 0.23 0.30
}
Element (472, "Hedgehog_Giant", EnemyWaylist)
{
	Resource "hedgehog_01.crf"
	Radius 2.3 0
	Scaling 1.35
	Speed 3.0
	Sound Steady "Hedgehog_Idle" 8.5
	Sound Footsteps "Default" 0.9
	RimLight 0.5 1.0		0.2 0.23 0.30
	Animation Walk "hedgehog_walk_loop_01.caf" 0.55
	Animation Attack "hedgehog_roll_loop_01.caf" 1.0
}
Element (473, "Toy_Block_A", Platform)
{
	Resource "sc_block_a.crf"
	Scaling 1.0
	Physic "SC_Block"
}
Element (474, "Toy_Block_B", Platform)
{
	Resource "sc_block_b.crf"
	Scaling 1.0
	Physic "SC_Block"
}
Element (475, "Toy_Block_C", Platform)
{
	Resource "sc_block_c.crf"
	Scaling 1.0
	Physic "SC_Block"
}
Element (476, "Toy_Block_D", Platform)
{
	Resource "sc_block_d.crf"
	Scaling 1.0
	Physic "SC_Block"
}
Element (477, "Gift_Big", Platform)
{
	Resource "sc_gift_a.crf"
	Scaling 1.0
	Physic "SC_Gift"
}
Element (478, "Gift_Deco_Red", Decoration)
{
	Resource "sc_gift_b.crf"
	Scaling 1.0
	NoCameraCollision
	Physic "SC_Gift"
}
Element (479, "Gift_Deco_Blue", Decoration)
{
	Resource "sc_gift_c.crf"
	Scaling 1.0
	NoCameraCollision
	Physic "SC_Gift"
}
Element (480, "Toy_Drum", Jumper)
{
	Resource "sc_drum.crf"
	Radius 1.7 0
	Scaling 1.0
	Speed 1.5
	Misc 0 12
	Effect Steady "jumper_air_02.fxt"
	Effect Triggered "jumper_air_action_02.fxt"
	Sound Steady "Jumper_Idle" -1
	Physic "SC_Pad"
}
Element (481, "Jack_Box", SelfMoving)
{
	Resource "sc_jack.crf"
	//        type    direction  interval   force
	TypeParam Push       0 1 0    4      0.42
	Scaling 1.0
	Physic "Buffer"
	Speed 20.0
	CCTBehaviour RideAndSlide
}
Element (482, "Jack_Case", Decoration)
{
	Resource "sc_jack_case.crf"
	Scaling 1.0
}
Element (483, "Nutcracker", Decoration)
{
	Resource "sc_nutcracker.crf"
	Scaling 1.0
	NoCameraCollision
	ShadowCaster
	Physic "SC_Nutcracker"
}
Element (484, "Airship", Mover)
{
	Resource "sc_airship.crf"
	Radius 2.2 0
	Scaling 1.0
	Speed 3.3
	Physic "SC_Airship"
	NoCameraCollision
	ShadowCaster
	NoRotation
}
Element (485, "Castle_Tower", Decoration)
{
	Resource "sc_tower.crf"
	Scaling 1.0
	NoCameraCollision
	Physic "SC_Tower"
}
Element (486, "Castle_Keep", Decoration)
{
	Resource "sc_keep.crf"
	Scaling 1.0
	NoCameraCollision
	Physic "SC_Tower"
}
Element (487, "Castle_Wall", Decoration)
{
	Resource "sc_castle_wall.crf"
	Scaling 1.0
	NoCameraCollision
}
Element (488, "Castle_Parapet", Rectform)
{
	Resource "sc_parapet.crf"
	Scaling 1.0
	Physic "SC_Parapet"
}
Element (489, "Snow_Fort", Rectform)
{
	Resource "sc_snowfort.crf"
	Scaling 1.0
	Physic "SC_SnowFort"
}
Element (490, "Candle", Decoration)
{
	Resource "sc_candle.crf"
	Scaling 1.0
	NoCameraCollision
	Physic "SC_Candle"
}
Element (491, "Candle_Tall", Decoration)
{
	Resource "sc_candle_tall.crf"
	Scaling 1.0
	NoCameraCollision
}
Element (492, "Garland_Way", Rectform)
{
	Resource "sc_garland_way.crf"
	Scaling 1.0
	Physic "SC_GarlandWay"
}
Element (493, "Wreath", Platform)
{
	Resource "sc_wreath.crf"
	Radius 2.1 0
	Scaling 1.0
	Physic "SC_Wreath"
}
Element (494, "Garland_Bow", Decoration)
{
	Resource "sc_garland_bow.crf"
	Scaling 1.0
	NoCameraCollision
	NoShadow
}
Element (495, "Sleigh", Decoration)
{
	Resource "sc_sleigh.crf"
	Scaling 1.0
	NoCameraCollision
	Physic "SC_Sleigh"
}
Element (496, "Wreath_Big", Platform)
{
	Resource "sc_wreath.crf"
	Radius 4.4 0
	Scaling 2.2
	Physic "SC_Wreath_Big"
}
Element (497, "Icicle_Falling", EnemyElevator)
{
	Resource "sc_icicle.crf"
	Radius 1.3 0
	Scaling 1.0
	Speed 6.0
	NoCameraCollision
	NoRotation
	NoShadow
}
Element (498, "Icicles", Decoration)
{
	Resource "sc_icicles.crf"
	Scaling 1.0
	NoCameraCollision
	NoShadow
}
Element (436, "Ice_Arch", Decoration)
{
	Resource "sc_ice_arch.crf"
	Scaling 1.0
	NoCameraCollision
}
Element (437, "Santa_House", Decoration)
{
	Resource "sc_house.crf"
	Scaling 1.0
	NoCameraCollision
	Physic "SC_House"
}
Element (438, "Gift_Santa", Platform)
{
	Resource "sc_gift_b.crf"
	Scaling 1.5
	NoCameraCollision
	Physic "SC_Gift_Santa"
}
Element (2020, "Tower_Clock", Decoration)
{
	Resource "sc_clock_tower.crf"
	Scaling 1.0
	NoCameraCollision
	Physic "SC_Tower_Clock"
}
Element (2021, "Tower_Mill", Decoration)
{
	Resource "sc_windmill.crf"
	Scaling 1.0
	NoCameraCollision
	Physic "SC_Tower_Mill"
}
Element (2022, "Mill_Sails", SelfRotating)
{
	Resource "sc_sails.crf"
	TypeParam Steady 0 0 -28 1 0
	Scaling 1.0
	Physic "SC_Sails"
	NoCameraCollision
	ShadowCaster
}
Element (2023, "Mill_Sails_X", SelfRotating)
{
	Resource "sc_sails.crf"
	TypeParam Steady -28 0 0 1 0
	Scaling 1.0
	Physic "SC_Sails_X"
	NoCameraCollision
	ShadowCaster
	Rotation 90
}
Element (2024, "Carousel", SelfRotating)
{
	Resource "sc_carousel.crf"
	TypeParam Steady 0 24 0 0.1 0
	Scaling 1.0
	Physic "SC_Carousel"
	NoCameraCollision
	ShadowCaster
	CCTBehaviour RideAndSlide
}
Element (2025, "Carousel_Pole", Decoration)
{
	Resource "sc_carousel_pole.crf"
	Scaling 1.0
	NoCameraCollision
	Physic "SC_Carousel_Pole"
}
Element (2026, "Tower_Light", Decoration)
{
	Resource "sc_lighthouse.crf"
	Scaling 1.0
	NoCameraCollision
	Physic "SC_Tower_Light"
}
Element (2027, "Beacon", Decoration)
{
	Resource "sc_beacon.crf"
	Scaling 1.0
	NoCameraCollision
	Physic "SC_Beacon"
}
Element (2028, "Star_Float", Mover)
{
	Resource "sc_star_float.crf"
	Radius 2.2 0
	Scaling 1.0
	Speed 3.3
	Physic "SC_Float"
	NoCameraCollision
	ShadowCaster
	NoRotation
}
Element (2029, "Wagon_Red", Platform)
{
	Resource "sc_wagon_a.crf"
	Scaling 1.0
	NoCameraCollision
	Physic "SC_Wagon"
}
Element (2030, "Wagon_Green", Platform)
{
	Resource "sc_wagon_b.crf"
	Scaling 1.0
	NoCameraCollision
	Physic "SC_Wagon"
}
Element (2031, "Engine", Platform)
{
	Resource "sc_engine.crf"
	Scaling 1.0
	NoCameraCollision
	Physic "SC_Engine"
}
Element (2032, "Tower_Viaduct", Rectform)
{
	Resource "sc_viaduct.crf"
	Scaling 1.0
	NoCameraCollision
	Physic "SC_Viaduct"
}
Element (2033, "Tower_Belfry", Decoration)
{
	Resource "sc_belfry.crf"
	Scaling 1.0
	NoCameraCollision
	Physic "SC_Belfry"
}
Element (2034, "Bell", SelfRotating)
{
	Resource "sc_bell.crf"
	TypeParam Pendular 0 0 30 4.6 0.0
	Scaling 1.0
	Physic "SC_Bell"
	NoCameraCollision
	ShadowCaster
}
Element (2035, "Bell_X", SelfRotating)
{
	Resource "sc_bell.crf"
	TypeParam Pendular 30 0 0 4.6 0.0
	Scaling 1.0
	Physic "SC_Bell_X"
	NoCameraCollision
	ShadowCaster
	Rotation 90
}
Element (2036, "Ferris_Wheel", SelfRotating)
{
	Resource "sc_ferris.crf"
	TypeParam Steady 0 0 6 1 0
	Scaling 1.0
	Physic "SC_Hub"
	NoCameraCollision
	ShadowCaster
}
Element (2037, "Ferris_Wheel_X", SelfRotating)
{
	Resource "sc_ferris.crf"
	TypeParam Steady 6 0 0 1 0
	Scaling 1.0
	Physic "SC_Hub_X"
	NoCameraCollision
	ShadowCaster
	Rotation 90
}
Element (2038, "Ferris_Frame", Decoration)
{
	Resource "sc_ferris_frame.crf"
	Scaling 1.0
	NoCameraCollision
}
Element (2039, "Tower_Works", Decoration)
{
	Resource "sc_factory.crf"
	Scaling 1.0
	NoCameraCollision
	Physic "SC_Tower_Works"
}
Element (2040, "Picture_Frame", Decoration)
{
	Resource "sc_frame.crf"
	Scaling 1.0
	NoCameraCollision
	Physic "SC_Frame"
}
Element (2041, "Sky_Lantern", Mover)
{
	Resource "sc_lantern.crf"
	Radius 2.2 0
	Scaling 1.0
	Speed 3.3
	Physic "SC_Float"
	NoCameraCollision
	ShadowCaster
	NoRotation
}
Element (2042, "Vane", SelfRotating)
{
	Resource "sc_vane.crf"
	TypeParam Steady 0 16 0 1 0
	Scaling 1.0
	Physic "SC_Vane"
	NoCameraCollision
	ShadowCaster
}
Element (2043, "Vane_Pole", Decoration)
{
	Resource "sc_vane_pole.crf"
	Scaling 1.0
	NoCameraCollision
}
Element (2044, "Crystals", Decoration)
{
	Resource "sc_crystals.crf"
	Scaling 1.0
	NoCameraCollision
	Physic "SC_Crystals"
}
Element (2045, "Crystals_Small", Decoration)
{
	Resource "sc_crystals.crf"
	Scaling 0.5
	NoCameraCollision
	Physic "SC_Crystals_Small"
}
Element (2046, "Nutcracker_Giant", Decoration)
{
	Resource "sc_nutcracker.crf"
	Scaling 2.5
	NoCameraCollision
	Physic "SC_Nutcracker_Giant"
}
Element (2047, "Crystals_Giant", Decoration)
{
	Resource "sc_crystals.crf"
	Scaling 2.6
	NoCameraCollision
	Physic "SC_Crystals_Giant"
}
Element (2000, "Guest_Troll", EnemyElevator)
{
	Resource "wintertroll_01.crf"
	Radius 0 0
	Scaling 1.3
	Speed 1.0
	RimLight 0.5 1.0		0.2 0.23 0.30
	Animation Walk "wintertroll_idle_loop_01.caf" 0.8
	Animation Idle "wintertroll_idle_loop_01.caf" 0.8
}
Element (2001, "Guest_Troll_Big", EnemyElevator)
{
	Resource "wintertroll_01.crf"
	Radius 0 0
	Scaling 2.6
	Speed 1.0
	RimLight 0.5 1.0		0.2 0.23 0.30
	Animation Walk "wintertroll_idle_loop_01.caf" 0.6
	Animation Idle "wintertroll_idle_loop_01.caf" 0.6
}
Element (2002, "Guest_Yeti", EnemyElevator)
{
	Resource "yeti_01.crf"
	Radius 0 0
	Scaling 1.7
	Speed 1.0
	RimLight 0.5 1.0		0.2 0.23 0.30
	Animation Walk "yeti_idle_loop_01.caf" 0.7
	Animation Idle "yeti_idle_loop_01.caf" 0.7
}
Element (2003, "Guest_Yeti_Little", EnemyElevator)
{
	Resource "yeti_01.crf"
	Radius 0 0
	Scaling 1.1
	Speed 1.0
	RimLight 0.5 1.0		0.2 0.23 0.30
	Animation Walk "yeti_idle_loop_01.caf" 0.9
	Animation Idle "yeti_idle_loop_01.caf" 0.9
}
Element (2004, "Guest_Snowman", EnemyElevator)
{
	Resource "snowman_01.crf"
	Radius 0 0
	Scaling 1.8
	Speed 1.0
	RimLight 0.5 1.0		0.2 0.23 0.30
	Animation Walk "snowman_idle_loop_01.caf" 0.7
	Animation Idle "snowman_idle_loop_01.caf" 0.7
}
Element (2005, "Guest_Snowman_Hop", EnemyElevator)
{
	Resource "snowman_01.crf"
	Radius 0 0
	Scaling 1.6
	Speed 1.0
	RimLight 0.5 1.0		0.2 0.23 0.30
	Animation Walk "snowman_jump_loop_01.caf" 0.7
	Animation Idle "snowman_jump_loop_01.caf" 0.7
}
Element (2006, "Guest_Penguin", EnemyElevator)
{
	Resource "penguin_01.crf"
	Radius 0 0
	Scaling 0.42
	Speed 1.0
	RimLight 0.5 1.0		0.2 0.23 0.30
	Animation Walk "penguin_walk_loop_01.caf" 0.8
	Animation Idle "penguin_walk_loop_01.caf" 0.8
}
Element (2007, "Guest_Hedgehog", EnemyElevator)
{
	Resource "hedgehog_01.crf"
	Radius 0 0
	Scaling 0.6
	Speed 1.0
	RimLight 0.5 1.0		0.2 0.23 0.30
	Animation Walk "hedgehog_walk_loop_01.caf" 0.7
	Animation Idle "hedgehog_walk_loop_01.caf" 0.7
}
Element (2008, "Guest_Raven", EnemyElevator)
{
	Resource "raven_01.crf"
	Radius 0 0
	Scaling 8
	Speed 1.0
	RimLight 0.5 1.0		0.2 0.23 0.30
	Animation Walk "raven_idle_loop_01.caf" 1.0
	Animation Idle "raven_idle_loop_01.caf" 1.0
}
)";

const char* const kPhysics = R"(
PhysicBody ("SC_Trunk")
{
	Shape Box "MoverLight" 1.05 8.0 2.1	Pos  0 -8.0 0
	Shape Box "MoverLight" 2.1 8.0 1.05	Pos  0 -8.0 0
	Shape Box "MoverLight" 0.7423 8.0 2.227	Pos  0 -8.0 0	Rot 0 45.0 0
	Shape Box "MoverLight" 0.7423 8.0 2.227	Pos  0 -8.0 0	Rot 0 -45.0 0
}
PhysicBody ("SC_Trunk_Big")
{
	Shape Box "MoverLight" 1.575 12.0 3.15	Pos  0 -12.0 0
	Shape Box "MoverLight" 3.15 12.0 1.575	Pos  0 -12.0 0
	Shape Box "MoverLight" 1.1135 12.0 3.3406	Pos  0 -12.0 0	Rot 0 45.0 0
	Shape Box "MoverLight" 1.1135 12.0 3.3406	Pos  0 -12.0 0	Rot 0 -45.0 0
}
PhysicBody ("SC_Pad")
{
	Shape Box "Ice" 0.7 0.45 1.4	Pos  0 -0.45 0
	Shape Box "Ice" 1.4 0.45 0.7	Pos  0 -0.45 0
	Shape Box "Ice" 0.4949 0.45 1.485	Pos  0 -0.45 0	Rot 0 45.0 0
	Shape Box "Ice" 0.4949 0.45 1.485	Pos  0 -0.45 0	Rot 0 -45.0 0
}
PhysicBody ("SC_Plank")
{
	Shape Box "MoverLight" 1.5 0.25 1.5	Pos  0 -0.25 0
}
PhysicBody ("SC_Float")
{
	Shape Box "MoverLight" 1.05 0.8 2.1	Pos  0 -0.8 0
	Shape Box "MoverLight" 2.1 0.8 1.05	Pos  0 -0.8 0
	Shape Box "MoverLight" 0.7423 0.8 2.227	Pos  0 -0.8 0	Rot 0 45.0 0
	Shape Box "MoverLight" 0.7423 0.8 2.227	Pos  0 -0.8 0	Rot 0 -45.0 0
}
PhysicBody ("SC_Float_Big")
{
	Shape Box "MoverLight" 1.575 1.0 3.15	Pos  0 -1.0 0
	Shape Box "MoverLight" 3.15 1.0 1.575	Pos  0 -1.0 0
	Shape Box "MoverLight" 1.113 1.0 3.34	Pos  0 -1.0 0	Rot 0 45.0 0
	Shape Box "MoverLight" 1.113 1.0 3.34	Pos  0 -1.0 0	Rot 0 -45.0 0
}
PhysicBody ("SC_Block")
{
	Shape Box "Wood" 1.5 1.5 1.5	Pos  0 -1.5 0
}
PhysicBody ("SC_Gift")
{
	Shape Box "Wood" 2.1 1.95 2.1	Pos  0 -1.95 0
}
PhysicBody ("SC_Airship")
{
	Shape Box "MoverLight" 2.25 0.6 2.25	Pos  0 -0.6 0
}
PhysicBody ("SC_Parapet")
{
	Shape Box "Pavement" 1.5 0.65 0.22	Pos  0 0.6 -1.28
}
PhysicBody ("SC_SnowFort")
{
	Shape Box "Snow" 1.6 0.75 0.42	Pos  0 0.7 0
}
PhysicBody ("SC_GarlandWay")
{
	Shape Box "Wood" 1.5 0.25 0.85	Pos  0 -0.25 0
}
PhysicBody ("SC_Wreath")
{
	Shape Box "Wood" 1 0.3 2	Pos  0 -0.3 0
	Shape Box "Wood" 2 0.3 1	Pos  0 -0.3 0
	Shape Box "Wood" 0.707 0.3 2.121	Pos  0 -0.3 0	Rot 0 45.0 0
	Shape Box "Wood" 0.707 0.3 2.121	Pos  0 -0.3 0	Rot 0 -45.0 0
}
PhysicBody ("SC_Wreath_Big")
{
	Shape Box "Wood" 2.15 0.5 4.3	Pos  0 -0.5 0
	Shape Box "Wood" 4.3 0.5 2.15	Pos  0 -0.5 0
	Shape Box "Wood" 1.52 0.5 4.56	Pos  0 -0.5 0	Rot 0 45.0 0
	Shape Box "Wood" 1.52 0.5 4.56	Pos  0 -0.5 0	Rot 0 -45.0 0
}
PhysicBody ("SC_Candle")
{
	Shape Box "Wood" 0.32 1.5 0.32	Pos  0 1.4 0
}
PhysicBody ("SC_Nutcracker")
{
	Shape Box "Wood" 1.2 3.3 1.0	Pos  0 3.2 0
}
PhysicBody ("SC_Sleigh")
{
	Shape Box "Wood" 1.5 0.6 0.72	Pos  0 0.6 0
}
PhysicBody ("SC_House")
{
	Shape Box "Wood" 5.5 1.9 4.1	Pos  0 1.9 0
	Shape Box "Wood" 4.95 0.3 5.0	Pos  3.3 6.4 0	Rot 0 0 -49.5
	Shape Box "Wood" 4.95 0.3 5.0	Pos  -3.3 6.4 0	Rot 0 0 49.5
	Shape Box "Pavement" 1.9 0.14 0.9	Pos  0 0.16 -4.7
	Shape Box "Pavement" 1.4 4.8 1.4	Pos  3.3 4.8 1.65
}
PhysicBody ("SC_Gift_Santa")
{
	Shape Box "Wood" 3.15 2.925 3.15	Pos  0 -2.925 0
}
PhysicBody ("SC_Tower")
{
	Shape Box "Pavement" 1.7 15.0 3.4	Pos  0 -15.0 0
	Shape Box "Pavement" 3.4 15.0 1.7	Pos  0 -15.0 0
	Shape Box "Pavement" 1.202 15.0 3.606	Pos  0 -15.0 0	Rot 0 45.0 0
	Shape Box "Pavement" 1.202 15.0 3.606	Pos  0 -15.0 0	Rot 0 -45.0 0
}
PhysicBody ("SC_Tower_Clock")
{
	Shape Box "Pavement" 2.9 16 2.9	Pos  0 -16 0
	Shape Box "Pavement" 3.35 3.25 3.35	Pos  0 3.25 0
	Shape Box "Pavement" 3.2 2.2 3.2	Pos  0 8.6 0
	Shape Box "Pavement" 1.8 2.6 1.8	Pos  0 13.4 0
}
PhysicBody ("SC_Tower_Mill")
{
	Shape Box "Pavement" 1.95 15 3.9	Pos  0 -14.1 0
	Shape Box "Pavement" 3.9 15 1.95	Pos  0 -14.1 0
	Shape Box "Pavement" 1.379 15 4.136	Pos  0 -14.1 0	Rot 0 45.0 0
	Shape Box "Pavement" 1.379 15 4.136	Pos  0 -14.1 0	Rot 0 -45.0 0
	Shape Box "Pavement" 2.5 5.5 2.5	Pos  0 6.4 0
}
PhysicBody ("SC_Sails")
{
	Kinematic
	Shape Box "Wood" 3.55 0.88 0.12	Pos  5.0 0.88 0.05
	Shape Box "Wood" 0.88 3.55 0.12	Pos  -0.88 5.0 0.05
	Shape Box "Wood" 3.55 0.88 0.12	Pos  -5.0 -0.88 0.05
	Shape Box "Wood" 0.88 3.55 0.12	Pos  0.88 -5.0 0.05
	Joint Revolute   0 0 1.0  0 0
}
PhysicBody ("SC_Sails_X")
{
	Kinematic
	Shape Box "Wood" 0.12 3.55 0.88	Pos  0.05 5.0 0.88
	Shape Box "Wood" 0.12 0.88 3.55	Pos  0.05 0.88 -5.0
	Shape Box "Wood" 0.12 3.55 0.88	Pos  0.05 -5.0 -0.88
	Shape Box "Wood" 0.12 0.88 3.55	Pos  0.05 -0.88 5.0
	Joint Revolute   1.0 0 0  0 0
}
PhysicBody ("SC_Carousel")
{
	Shape Box "Wood" 2.75 0.42 5.5	Pos  0 -0.42 0
	Shape Box "Wood" 5.5 0.42 2.75	Pos  0 -0.42 0
	Shape Box "Wood" 1.944 0.42 5.833	Pos  0 -0.42 0	Rot 0 45.0 0
	Shape Box "Wood" 1.944 0.42 5.833	Pos  0 -0.42 0	Rot 0 -45.0 0
	Joint Revolute   0 1.0 0  0 0
}
PhysicBody ("SC_Carousel_Pole")
{
	Shape Box "Wood" 1.0 2.6 1.0	Pos  0 2.6 0
}
PhysicBody ("SC_Tower_Light")
{
	Shape Box "Pavement" 1.8 15 3.6	Pos  0 -15 0
	Shape Box "Pavement" 3.6 15 1.8	Pos  0 -15 0
	Shape Box "Pavement" 1.273 15 3.818	Pos  0 -15 0	Rot 0 45.0 0
	Shape Box "Pavement" 1.273 15 3.818	Pos  0 -15 0	Rot 0 -45.0 0
	Shape Box "Pavement" 1.2 8.9 2.4	Pos  0 8.8 0
	Shape Box "Pavement" 2.4 8.9 1.2	Pos  0 8.8 0
	Shape Box "Pavement" 0.848 8.9 2.545	Pos  0 8.8 0	Rot 0 45.0 0
	Shape Box "Pavement" 0.848 8.9 2.545	Pos  0 8.8 0	Rot 0 -45.0 0
	Shape Box "Pavement" 1.2 2.3 1.2	Pos  0 20 0
}
PhysicBody ("SC_Beacon")
{
	Shape Box "Iron" 1.25 0.18 1.25	Pos  0 0.17 0
	Shape Box "Iron" 1.05 1.6 1.05	Pos  0 1.9 0
}
PhysicBody ("SC_Wagon")
{
	Shape Box "Wood" 1.6 1.75 4.25	Pos  0 -1.75 0
}
PhysicBody ("SC_Engine")
{
	Shape Box "Wood" 1.6 1.6 1.85	Pos  0 -1.6 -2.9
	Shape Box "Iron" 1.1 1.3 2.9	Pos  0 -1.87 1.4
	Shape Box "Iron" 0.5 1.1 0.5	Pos  0 0.4 3.7
	Shape Box "Iron" 0.4 0.35 0.4	Pos  0 -0.3 1.6
}
PhysicBody ("SC_Viaduct")
{
	Shape Box "Snow" 4.5 2.2 2.0	Pos  0 -2.2 0
	Shape Box "Pavement" 0.75 14 1.95	Pos  -3.75 -18 0
	Shape Box "Pavement" 0.75 14 1.95	Pos  3.75 -18 0
}
PhysicBody ("SC_Belfry")
{
	Shape Box "Pavement" 0.85 20 0.85	Pos  -5.4 -12 0
	Shape Box "Pavement" 0.85 20 0.85	Pos  5.4 -12 0
}
PhysicBody ("SC_Bell")
{
	Kinematic
	Shape Box "HeavyNoFriction" 1.15 0.75 1.15	Pos  0 -5.85 0
	Shape Box "HeavyNoFriction" 0.75 0.7 0.75	Pos  0 -4.6 0
	Joint Revolute   0 0 1.0  0 0
}
PhysicBody ("SC_Bell_X")
{
	Kinematic
	Shape Box "HeavyNoFriction" 1.15 0.75 1.15	Pos  0 -5.85 0
	Shape Box "HeavyNoFriction" 0.75 0.7 0.75	Pos  0 -4.6 0
	Joint Revolute   1.0 0 0  0 0
}
PhysicBody ("SC_Hub")
{
	Kinematic
	Shape Box "Iron" 0.7 0.7 2.4	Pos  0 0 0
	Joint Revolute   0 0 1.0  0 0
}
PhysicBody ("SC_Hub_X")
{
	Kinematic
	Shape Box "Iron" 2.4 0.7 0.7	Pos  0 0 0
	Joint Revolute   1.0 0 0  0 0
}
PhysicBody ("SC_Vane")
{
	Kinematic
	Shape Box "Iron" 0.4 0.4 0.4	Pos  0 0.3 0
	Joint Revolute   0 1.0 0  0 0
}
PhysicBody ("SC_Tower_Works")
{
	Shape Box "Pavement" 9 18.5 5.5	Pos  0 -11.5 0
	Shape Box "Pavement" 1.1 6 3.4	Pos  5.8 13 0
}
PhysicBody ("SC_Frame")
{
	Shape Box "Wood" 0.5 3.95 0.38	Pos  -3.8 3.05 0
	Shape Box "Wood" 0.5 3.95 0.38	Pos  3.8 3.05 0
	Shape Box "Wood" 4.3 0.5 0.38	Pos  0 6.5 0
}
PhysicBody ("SC_Crystals")
{
	Shape Box "Ice" 1.2 11 1.2	Pos  0 -3 0
	Shape Box "Ice" 2.3 8.5 1.6	Pos  0 -5.5 0
}
PhysicBody ("SC_Crystals_Small")
{
	Shape Box "Ice" 0.65 5.5 0.65	Pos  0 -1.5 0
	Shape Box "Ice" 1.2 4.2 0.8	Pos  0 -2.8 0
}
PhysicBody ("SC_Nutcracker_Giant")
{
	Shape Box "Wood" 3.0 8.25 2.5	Pos  0 8.0 0
}
PhysicBody ("SC_Crystals_Giant")
{
	Shape Box "Ice" 3.3 28.0 3.3	Pos  0 -8.0 0
	Shape Box "Ice" 5.6 22.0 4.0	Pos  0 -14.0 0
}
)";

std::string Without(const std::string& list) {
    std::string s = list;
    for (size_t a; (a = s.find(kFrom)) != std::string::npos;) {
        const size_t b = s.find(kTo, a);
        size_t end = b == std::string::npos ? s.size() : b + std::char_traits<char>::length(kTo);
        while (end < s.size() && (s[end] == '\r' || s[end] == '\n')) ++end;
        while (a > 0 && (s[a - 1] == '\r' || s[a - 1] == '\n')) --a;
        s.replace(a, end - a, end < s.size() ? "\r\n\r\n" : "");
    }
    return s;
}

std::string With(const std::string& list, const char* block) {
    std::string s = Without(list);
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n')) s.pop_back();
    s += std::string("\n\n") + kFrom + "\n// version " + std::to_string(kVersion) + block + kTo + "\n";
    return s;
}
} // namespace scit::random::own
