/**
*  fsm_c_switch_common.c
*
*    Functions common to switch and event table
*
*    FSMLang (fsm) - A Finite State Machine description language.
*    Copyright (C) 2024  Steven Stanton
*
*    This program is free software; you can redistribute it and/or modify
*    it under the terms of the GNU General Public License as published by
*    the Free Software Foundation; either version 2 of the License, or
*    (at your option) any later version.
*
*    This program is distributed in the hope that it will be useful,
*    but WITHOUT ANY WARRANTY; without even the implied warranty of
*    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
*    GNU General Public License for more details.
*
*    You should have received a copy of the GNU General Public License
*    along with this program; if not, write to the Free Software
*    Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*
*    Steven Stanton
*    fsmlang@pesticidesoftware.com
*
*    For the latest on FSMLang: https://fsmlang.github.io
*
*    And, finally, your possession of this source code implies nothing.
*
*    File created by Steven Stanton
*
*  Long Description:
*
*/
#include "fsm_c_switch_common.h"
#include "ancestry.h"
#include "fsm_c_utils.h"

#if defined (CYGWIN) || defined (LINUX)
	#include <stdio.h>
	#include <ctype.h>
	#include <unistd.h>
#endif
#if defined (LINUX) || defined (VS) || defined (CYGWIN)
	#include <time.h>
#endif
#include <string.h>
#include <stdlib.h>

static bool            cswitch_sub_machine_declare_transition_fn_are(pLIST_ELEMENT,void*);

void cswitchMachineHeaderEnd(pFSMCOutputGenerator pfsmcog, bool needNoOp)
{
	pCMachineData pcmd = pfsmcog->pcmd;
	pMACHINE_INFO pmi  = pfsmcog->pcmd->pmi;

   ITERATOR_CALLBACK_HELPER ich = { 0 };

   ich.pcmd      = pcmd;
   ich.ih.pmi    = pmi;
   ich.needNoOp  = needNoOp;

   /* typedef transition functions, if we have any */
   switchTransitionFnTypedef(pfsmcog);

   /* declare the action functions themselves */
   iterate_list(pmi->action_list, declare_action_function, &ich);

   /* declare the dummy, or no op action */
   if (needNoOp)
   {
      print_action_function_declaration(pcmd
										, empty_cell_fn ? empty_cell_fn : "noAction"
										);
   }
   fprintf(pcmd->hFile, "\n");
 
   /* declare any machine transition function */
   if (pmi->machineTransition)
   {
      fprintf(pcmd->hFile
              , "void UFMN(%s)(p%s,%s);\n\n"
              , pmi->machineTransition->name
              , fsmType(pcmd)
              , stateType(pcmd)
              );
   }

   /* declare any transition functions */
   if (pmi->modFlags & mfActionsReturnStates)
   {
      if (pmi->transition_fn_list->count)
      {
         fprintf(pcmd->hFile
                 , "%s %s_noTransitionFn(FSM_TYPE_PTR);\n"
				 , stateType(pcmd)
                 , machineName(pcmd)
                );

         iterate_list(pmi->transition_fn_list
                      , declare_transition_fn_ars
                      , &ich
                      );

         iterate_list(pmi->transition_list
                      , declare_state_only_transition_functions_ars
                      , &ich
                      );
      }
      fprintf(pcmd->hFile, "\n");
   }
   else
   {
      if (pmi->transition_fn_list->count)
      {
         iterate_list(pmi->transition_fn_list
                      , declare_transition_fn_are
                      , &ich
                      );
      }
      fprintf(pcmd->hFile, "\n");
   }

   /* declare any entry or exit functions */
   if (pmi->states_with_entry_fns_count || pmi->states_with_exit_fns_count)
   {
      iterate_list(pmi->state_list
                   , declare_state_entry_and_exit_functions
                   , &ich
                   );
      fprintf(pcmd->hFile, "\n");
   }

   /* declare needed data translators */
   if (pmi->data_block_count)
   {
      iterate_list(pmi->event_list, declare_data_translator_functions, &ich);
      fprintf(pcmd->hFile, "\n");
   }

   if (pmi->native_epilogue)
       print_native_epilogue(pcmd, pmi);

}

void writeOriginalSwitchFSMLoopAre(pFSMCOutputGenerator pfsmcog)
{
	pCMachineData pcmd = pfsmcog->pcmd;
    pMACHINE_INFO pmi  = pcmd->pmi;

	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

   char *tabstr = "\t";

   fprintf(pcmd->cFile
		   , "\twhile (e != %s_noEvent) {\n\n"
		   , pmi->name->name
		   );
   FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* while %s: %u */\n", __FILE__, __LINE__);

   printFSMMachineDebugBlock(pcmd, pmi, false);

   fprintf(pcmd->cFile
           , "\t\t/* This is read-only data to facilitate error reporting in action functions */\n"
           );
   fprintf(pcmd->cFile
           , "\t\tpfsm->event = %s;\n\n"
           , (pmi->modFlags & mfActionsReturnVoid) ? "event" : "e"
           );

   if (pmi->machine_list)
   {
      fprintf(pcmd->cFile
              , "\t\tif (e < %s_noEvent)\n\t\t{\n"
              , pmi->name->name
              );
      tabstr = "\t\t";
   }

   writeCFSMLoopInnards(tabstr);

   if (pmi->machine_list)
   {
      fprintf(pcmd->cFile
              , "\t\t}\n\t\telse\n\t\t{\n"
              );
	  fprintf(pcmd->cFile
			  , "\t\t\t\te ="
			  );

      fprintf(pcmd->cFile
              , "%sfindAndRunSubMachine(pfsm, e)%s;"
			  , pmi->submachine_inhibitor_count ? " doNotInhibitSubMachines(pfsm->state) ? " : " "
			  , pmi->submachine_inhibitor_count ? " : THIS(noEvent)" : ""
              );
      fprintf(pcmd->cFile
              , "\n\t\t}\n"
              );

   }

   fprintf(pcmd->cFile
		   , "\n\t}\n"
		   );
   FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* end while %s: %u */\n", __FILE__, __LINE__);

}

void writeOriginalSwitchFSMLoopArv(pFSMCOutputGenerator pfsmcog)
{
	pCMachineData pcmd = pfsmcog->pcmd;
	pMACHINE_INFO pmi  = pcmd->pmi;

	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

   char *tabstr = "\t";

   printFSMMachineDebugBlock(pcmd, pmi, false);

   fprintf(pcmd->cFile
           , "\t\t/* This is read-only data to facilitate error reporting in action functions */\n"
           );

   fprintf(pcmd->cFile
           , "\t\tpfsm->event = %s;\n\n"
		   , (pmi->data_block_count == 0) ? "event" : "e"
           );

   if (pmi->machine_list)
   {
      fprintf(pcmd->cFile
              , "\t\tif (%s < THIS(%s))\n\t\t{\n"
			  , (pmi->data_block_count == 0) ? "event" : "e"
			  , pmi->modFlags & ACTIONS_RETURN_FLAGS ? "numEvents" : "noEvent"
              );
      tabstr = "\t\t";
   }

   writeCFSMLoopInnards(tabstr);

   if (pmi->machine_list)
   {
      fprintf(pcmd->cFile
              , "\t\t}\n\t\telse\n\t\t{\n"
              );

      if (pmi->submachine_inhibitor_count)
      {
         fprintf(pcmd->cFile
                 , "\t\t\tif (doNotInhibitSubMachines(pfsm->state))\n\t"
                 );
      }

      fprintf(pcmd->cFile
              , "\t\t\tfindAndRunSubMachine(pfsm, e);"
              );
      fprintf(pcmd->cFile
              , "\n\t\t}\n"
              );
   }

}

void writeOriginalSwitchFSMLoopArs(pFSMCOutputGenerator pfsmcog)
{
	pCMachineData pcmd = pfsmcog->pcmd;
	pMACHINE_INFO pmi  = pcmd->pmi;

	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

   char *tabstr = "\t";

   printFSMMachineDebugBlock(pcmd, pmi, false);

   fprintf(pcmd->cFile
           , "\t\t/* This is read-only data to facilitate error reporting in action functions */\n"
           );
   fprintf(pcmd->cFile
           , "\t\tpfsm->event = %s;\n\n"
		   , (pmi->data_block_count == 0) ? "event" : "e"
           );

   if (pmi->machine_list)
   {
      fprintf(pcmd->cFile
              , "\t\tif (%s < THIS(%s))\n\t\t{\n"
			  , (pmi->data_block_count == 0) ? "event" : "e"
			  , pmi->modFlags & ACTIONS_RETURN_FLAGS ? "numEvents" : "noEvent"
              );
      tabstr = "\t\t";
   }

   writeCFSMLoopInnards(tabstr);

   if (pmi->machine_list)
   {
      fprintf(pcmd->cFile
              , "\t\t}\n\t\telse\n\t\t{\n"
              );

      if (pmi->submachine_inhibitor_count)
      {
         fprintf(pcmd->cFile
                 , "\t\t\tif (doNotInhibitSubMachines(pfsm->state))\n\t"
                 );
      }

      fprintf(pcmd->cFile
              , "\t\t\tfindAndRunSubMachine(pfsm, e);"
              );
      fprintf(pcmd->cFile
              , "\n\t\t}\n"
              );
   }

}

void cswitchSubMachineHeaderEnd(pFSMCOutputGenerator pfsmcog, bool needNoOp)
{
   pCMachineData pcmd = pfsmcog->pcmd;
   pMACHINE_INFO pmi  = pfsmcog->pcmd->pmi;

   FSMLANG_DEVELOP_PRINTF(generate_instance ? pcmd->hFile : pcmd->pubHFile
						  , "/* FSMLANG_DEVELOP: %s */\n"
						  , __func__
						  );

   ITERATOR_CALLBACK_HELPER ich = { 0 };
   ich.pcmd      = pcmd;
   ich.ih.pmi    = pmi;
   ich.needNoOp  = needNoOp;

   /* typedef transition functions, if we have any */
   switchTransitionFnTypedef(pfsmcog);

   /* declare the action functions themselves */
   iterate_list(pmi->action_list, declare_action_function, &ich);

   /* declare the dummy, or no op action */
   if (needNoOp)
   {
      print_action_function_declaration(pcmd
										 , empty_cell_fn ? empty_cell_fn : "noAction"
										);
   }

   fprintf(pcmd->hFile
           , "\n"
          );

   /* declare any machine transition function */
   if (pmi->machineTransition)
   {
      fprintf(pcmd->hFile
              , "void UFMN(%s)(p%s,%s);\n\n"
              , pmi->machineTransition->name
              , fsmType(pcmd)
              , stateType(pcmd)
              );
   }

   /* declare any transition functions */
   if (pmi->modFlags & mfActionsReturnStates)
   {
      if (pmi->transition_fn_list->count)
      {
         print_transition_fn_declaration_ars(pcmd, pcmd->hFile, "noTransition");

         iterate_list(pmi->transition_fn_list
                      , declare_transition_fn_ars
                      , &ich
                      );
      }

   }
   else
   {
      if (pmi->transition_fn_list->count)
      {
         iterate_list(pmi->transition_fn_list
                      , cswitch_sub_machine_declare_transition_fn_are
                      , &ich
                      );
      }

   }

   fprintf(pcmd->cFile, "\n");

   iterate_list(pmi->event_list
				, sub_machine_declare_data_translator_functions
				, &ich
				);

   /* declare any entry or exit functions */
   if (pmi->states_with_entry_fns_count || pmi->states_with_exit_fns_count)
   {
      iterate_list(pmi->state_list, declare_state_entry_and_exit_functions, &ich);
      fprintf(pcmd->hFile, "\n");
   }

   if (pmi->native_epilogue)
       print_native_epilogue(pcmd, pmi);

}

static bool cswitch_sub_machine_declare_transition_fn_are(pLIST_ELEMENT pelem, void *data)
{
   pITERATOR_CALLBACK_HELPER pich        = ((pITERATOR_CALLBACK_HELPER)data);
   pID_INFO          ptransition = ((pID_INFO)pelem->mbr);

   fprintf(pich->pcmd->hFile
		   , "TR_FN_RETURN_TYPE UFMN(%s)(p%s,%s);\n"
		   , ptransition->name
		   , fsmType(pich->pcmd)
		   , eventType(pich->pcmd)
		   );

   return false;

}

void writeOriginalSwitchSubFSMLoopAre(pFSMCOutputGenerator pfsmcog)
{
	pCMachineData pcmd = pfsmcog->pcmd;
	pMACHINE_INFO pmi  = pcmd->pmi;
	char          *tab = pmi->machine_list ? "\t\t" : "";

	if (pmi->modFlags & ARTIFACTS_IMPLEMENTING_FLAGS)
	{
		fprintf(pcmd->cFile
			   , "\tdo\n\t{\n\n"
			   );
	}
	else
	{
		fprintf(pcmd->cFile
			   , "\twhile (((e != THIS(noEvent)) && (e >= THIS(firstEvent)))\n"
			   );

		if (pmi->machine_list)
		{
		   fprintf(pcmd->cFile, "\t       && (e < THIS(lastEvent))");
		}

		fprintf(pcmd->cFile, "\t      )\n\t{\n\n");
	}

   printFSMSubMachineDebugBlock(pcmd, pmi, false);

   fprintf(pcmd->cFile
           , "\t\t/* This is read-only data to facilitate error reporting in action functions */\n"
           );
   fprintf(pcmd->cFile
           , "\t\tpfsm->event = %s;\n\n"
           , (pmi->modFlags & mfActionsReturnVoid) ? "event" : "e"
           );

   if (pmi->machine_list)
   {
	   fprintf(pcmd->cFile
			   , "\t\tif ((e >= THIS(firstEvent)) && (e < THIS(noEvent)))\n\t\t{\n"
			   );
   }

   writeCFSMLoopInnards(tab);

   if (pmi->machine_list)
   {
       fprintf(pcmd->cFile
               , "\n\t\t}\n\t\telse if ((e > THIS(noEvent)) && (e < THIS(lastEvent)))\n\t\t{\n\t\t\te ="
              );

       if (pmi->submachine_inhibitor_count)
       {
          fprintf(pcmd->cFile
                  , "\t\t\t(!doNotInhibitSubMachines(pfsm->state))\n\t\t\t\t? THIS(noEvent)\n\t\t\t\t:"
                  );
       }

       fprintf(pcmd->cFile
               , " findAndRunSubMachine(pfsm, e);\n\t\t}\n"
               );
   }

   if (pmi->modFlags & ARTIFACTS_IMPLEMENTING_FLAGS)
   {
	   fprintf(pcmd->cFile
			  , "\n\t} while (((e != THIS(noEvent)) && (e >= THIS(firstEvent)))"
			  );

	   if (pmi->machine_list)
	   {
		  fprintf(pcmd->cFile, "\n\t       && (e < THIS(lastEvent))\n\t\t");
	   }

	   fprintf(pcmd->cFile, ");\n");
   }
   else
   {
	   fprintf(pcmd->cFile, "\n\t}\n");
   }

   if (add_profiling_macros && profile_sub_fsms)
   {
	   fprintf(pcmd->cFile, "\n\tFSM_EXIT(pfsm);\n\n");
   }

   fprintf(pcmd->cFile
           , "\n\treturn e == THIS(noEvent) ? PARENT(noEvent) : e;"
           );

}

void writeOriginalSwitchSubFSMLoopArv(pFSMCOutputGenerator pfsmcog)
{
   pCMachineData pcmd = pfsmcog->pcmd;
   pMACHINE_INFO pmi  = pcmd->pmi;
   char *tab          = pmi->has_single_pai_events ? "\t" : "";

   FSMLANG_DEVELOP_PRINTF(pfsmcog->pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

   printFSMSubMachineDebugBlock(pcmd, pmi, false);

   fprintf(pcmd->cFile
           , "\t/* This is read-only data to facilitate error reporting in action functions */\n"
           );

   fprintf(pcmd->cFile
           , "\tpfsm->event = event;\n\n"
           );

   if (pmi->machine_list)
   {
	   fprintf(pcmd->cFile
			   , "%s\tif (((%s >= THIS(firstEvent)) && (%s < THIS(noEvent)))\n"
			   , tab
			   , pmi->modFlags & ACTIONS_RETURN_FLAGS ? "event" : "e"
			   , pmi->modFlags & ACTIONS_RETURN_FLAGS ? "event" : "e"
			   );

	   if (pmi->modFlags & ARTIFACTS_IMPLEMENTING_FLAGS)
	   {
		   print_ancestor_event_conditional(pcmd->cFile
											, pcmd
											, tab
											, pmi->modFlags & ACTIONS_RETURN_FLAGS
											  ? "event"
											  : "e"
											);
	   }

	   fprintf(pcmd->cFile
			   , "%s\t   )\n\t\t{\n"
			   , tab
			   );

   }

   writeCFSMLoopInnards("");

   if (pmi->machine_list)
   {
       fprintf(pcmd->cFile
               , "\t}\n\telse if ((event > THIS(noEvent))\n\t\t&& (event < THIS(lastEvent)))\n\t{\n\t\t"
              );

	   fprintf(pcmd->cFile
			   , "%sfindAndRunSubMachine(pfsm, event);\n\t}\n"
			   , pmi->submachine_inhibitor_count ? "if (doNotInhibitSubMachines(pfsm->state))\n\t\t\t  " : ""
			   );
   }

   if (add_profiling_macros && profile_sub_fsms)
   {
	   fprintf(pcmd->cFile, "\n\tFSM_EXIT(pfsm);\n");
   }

   if (pcmd->parent_pcmd->pmi->heterogeneous_children)
   {
	   fprintf(pcmd->cFile, "\n\t(void) preturn_event;\n");
   }

   FSMLANG_DEVELOP_PRINTF(pfsmcog->pcmd->cFile, "/* FSMLANG_DEVELOP: End %s */\n", __func__);
}

void writeOriginalSwitchSubFSMLoopArs(pFSMCOutputGenerator pfsmcog)
{
   pCMachineData pcmd = pfsmcog->pcmd;
   pMACHINE_INFO pmi  = pcmd->pmi;

   FSMLANG_DEVELOP_PRINTF(pfsmcog->pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

   printFSMSubMachineDebugBlock(pcmd, pmi, false);

   fprintf(pcmd->cFile
           , "\t/* This is read-only data to facilitate error reporting in action functions */\n"
           );

   fprintf(pcmd->cFile
           , "\tpfsm->event = event;\n\n"
           );

   fprintf(pcmd->cFile
		  , "\tif ((event >= THIS(firstEvent)) && (event < THIS(noEvent)))\n\t{\n"
		  );

   writeCFSMLoopInnards("\t");

   fprintf(pcmd->cFile, "\t}\n");

   if (pmi->machine_list)
   {
       fprintf(pcmd->cFile
               , "\telse if ((event > THIS(noEvent))\n\t\t\t&& (event < THIS(lastEvent)))\n\t{\n\t\t"
              );

	   fprintf(pcmd->cFile
			   , "%sfindAndRunSubMachine(pfsm, event);\n\t}\n"
			   , pmi->submachine_inhibitor_count ? "if (doNotInhibitSubMachines(pfsm->state))\n\t\t\t\t  " : ""
			   );
   }

   if (add_profiling_macros && profile_sub_fsms)
   {
	   fprintf(pcmd->cFile, "\n\tFSM_EXIT(pfsm);\n\n");
   }

   FSMLANG_DEVELOP_PRINTF(pfsmcog->pcmd->cFile, "/* FSMLANG_DEVELOP: End %s */\n", __func__);
}

void switchTransitionFnTypedef(pFSMCOutputGenerator pfsmcog)
{
	pCMachineData pcmd = pfsmcog->pcmd;
	pMACHINE_INFO pmi  = pfsmcog->pcmd->pmi;

	FSMLANG_DEVELOP_PRINTF(generate_instance ? pcmd->hFile : pcmd->pubHFile
						   , "/* FSMLANG_DEVELOP: %s */\n"
						   , __func__
						   );

	if (pmi->transition_fn_list->count)
	{
		if (compact_action_array)
		{
			fprintf(generate_instance ? pcmd->hFile : pcmd->pubHFile
					, "typedef struct _transition_fn_return_ TRANSITION_FN_RETURN;\n"
				   );
			fprintf(generate_instance ? pcmd->hFile : pcmd->pubHFile
					, "struct _transition_fn_return_\n{\n\t%s s_enum;\n\t%s s_fn;\n};\n\n"
					, stateType(pcmd)
					, stateFnType(pcmd)
				   );
		}
		fprintf(generate_instance ? pcmd->hFile : pcmd->pubHFile
				, "typedef %s (*%s)(p%s,%s);\n\n"
				, compact_action_array ? "TRANSITION_FN_RETURN" : stateType(pcmd)
				, transitionFnType(pcmd)
				, fsmType(pcmd)
				, eventType(pcmd)
				);
	}
}

void empty(pFSMCOutputGenerator pfsmcog)
{
	(void) pfsmcog;
}

void handleStateTransitionActions(pCMachineData pcmd, pMACHINE_INFO pmi, unsigned tab_level)
{
	FSMLANG_DEVELOP_PRINTF(pcmd->cFile
						   , "/* FSMLANG_DEVELOP: %s */\n"
						   , __func__
						   );

	if (pmi->executes_fns_on_state_transitions)
	{

		if (pmi->modFlags & mfActionsReturnStates)
		{
			fprintf(pcmd->cFile, "\n");
			print_tab_levels(pcmd->cFile,tab_level);
			fprintf(pcmd->cFile
					, "\tif (s != STATE(noTransition))\n"
					);
			
			print_tab_levels(pcmd->cFile,tab_level);
			fprintf(pcmd->cFile
					, "\t{\n"
					);
			tab_level++;
		}

		fprintf(pcmd->cFile, "\n");

		print_tab_levels(pcmd->cFile,tab_level);
		fprintf(pcmd->cFile
				, "\tif (s != pfsm->state)\n"
			   );
		print_tab_levels(pcmd->cFile,tab_level);
		fprintf(pcmd->cFile
				, "\t{\n"
				);

		if (pmi->machineTransition)
		{
		   print_tab_levels(pcmd->cFile,tab_level);
		   fprintf(pcmd->cFile
				   , "\t\tUFMN(%s)(pfsm,s);\n"
				   , pmi->machineTransition->name
				   );
		}

		char *param = FDPC(pcmd->cFile, (pmi->states_implemented_by_machine != 0))
				 ? "pfsm, "
				 : pmi->data ? "&pfsm->data, " : ""
				 ;
		if (pmi->states_with_exit_fns_count)
		{
		   print_tab_levels(pcmd->cFile,tab_level);
		   fprintf(pcmd->cFile
				   ,"\t\trunAppropriateExitFunction(%spfsm->state);\n"
				   , param
				   );
		}

		if (pmi->states_with_entry_fns_count)
		{
		   print_tab_levels(pcmd->cFile,tab_level);
		   fprintf(pcmd->cFile
				   ,"\t\trunAppropriateEntryFunction(%ss);\n"
				   , param
				   );
		}

		print_tab_levels(pcmd->cFile,tab_level);
		fprintf(pcmd->cFile
				, "\t}\n"
				);

		if (pmi->modFlags & mfActionsReturnStates)
		{
			tab_level--;
			fprintf(pcmd->cFile, "\n");
			print_tab_levels(pcmd->cFile,tab_level);
			fprintf(pcmd->cFile
					, "\t}\n"
					);
		}

	}

}

