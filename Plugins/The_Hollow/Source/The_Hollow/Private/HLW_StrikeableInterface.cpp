// Fill out your copyright notice in the Description page of Project Settings.


#include "HLW_StrikeableInterface.h"

// Add default functionality here for any IHLW_StrikeableInterface functions that are not pure virtual.

/*


 How the Player Uses It (Blueprint or C++)

• In Blueprint (BP_Player): Click Class Settings -> under Implemented 
Interfaces, add HLW Strikeable Interface -> double-click Event On Receive 
Enemy Strike in the My Blueprint panel:
	• Branch (bIsWeakened):
		• False: Set bIsWeakened = true -> play hurt sound/screen 
		vignette/camera stagger.
		• True: Trigger Player Death / Game Over screen.
• Healing: Whenever the player uses a healing station/item, simply set 
bIsWeakened = false and clear the hurt vignette.

*/
