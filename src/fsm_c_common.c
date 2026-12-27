/**
*  fsm_c_common.c
*
*    Functions common to C machine creation.
*
*    FSMLang (fsm) - A Finite State Machine description language.
*    Copyright (C) 2022  Steven Stanton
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
*    ringwinner@users.sourceforge.net
*
*    For the latest on FSMLang: http://fsmlang.sourceforge.net
*
*    And, finally, your possession of this source code implies nothing.
*
*  Long Description:
*
*   Date        Author      Description of change
*   8/24/2022      sstanton  Initial Version
*/

#include "fsm_c_common.h"
#include "fsm_unused.h"
#include "ancestry.h"
#include "util_file_inclusion.h"
#include "revision.h"
#include "fsm_c_common_submach.h"
#include "fsm_c_utils.h"

#include <stdio.h>
#include <ctype.h>
#include <unistd.h>

#if defined (LINUX) || defined (VS) || defined (CYGWIN)
	#include <time.h>
#endif
#include <string.h>
#include <stdlib.h>

#if !defined (LEX_DEBUG)
	#if defined (VS)
		#include "parser.h"
	#else
		#include "y.tab.h"
	#endif
#else
	#include "lexer_debug.h"
#endif

typedef enum
{
	smfn_normal
	, smfn_translator
} smfn_e;

bool generate_weak_fns                   = true;
bool core_logging_only                   = false;
bool convenience_macros_in_public_header = true;
bool add_profiling_macros                = false;
bool profile_sub_fsms                    = false;
bool inhibiting_states_share_events      = false;

static char  *eventXRefFormat0Str = "\t%5u  ";
static char  *eventXRefFormat1Str = "_%s\n";
static char  *void_str  = "void";
static char  *empty_str  = "";

static bool declare_event_user_data_structs(pLIST_ELEMENT, void *);
static bool possibly_add_macro_parameter(pLIST_ELEMENT, void *);
static bool possibly_invoke_sub_machine_macro(pLIST_ELEMENT, void *);
static bool print_pointers_to_sub_machines(pLIST_ELEMENT, void *);
static bool declare_event_user_data_union_mbrs(pLIST_ELEMENT, void *);
static bool print_sub_machine_as_enum_member(pLIST_ELEMENT, void *);
static bool declare_sub_machine_if(pLIST_ELEMENT, void *);
static bool define_weak_action_function(pLIST_ELEMENT, void *);
static bool define_weak_user_transition_function(pLIST_ELEMENT, void *);
static bool define_event_passing_actions(pLIST_ELEMENT, void *);
static bool print_event_macro(pLIST_ELEMENT, void *);
static bool declare_shared_event_lists(pLIST_ELEMENT, void *);
static bool declare_shared_event_data_blocks(pLIST_ELEMENT, void *);
static void declare_parent_event_reference_data_structures(pCMachineData, pMACHINE_INFO);
static void declare_artifact_implementing_machine_run_functions(pCMachineData);
static bool declare_artifact_implementing_machine_run_function(pLIST_ELEMENT,void*);
static bool define_artifact_implementing_machine_run_function(pLIST_ELEMENT,void*);
static void print_artifact_implementing_machine_run_function_signature(pCMachineData,pMACHINE_INFO,FILE*,DECLARE_OR_DEFINE);
static void define_parent_event_reference_elements(pCMachineData, pMACHINE_INFO);
static bool define_shared_event_lists(pLIST_ELEMENT, void *);
static bool reference_shared_event_data_blocks(pLIST_ELEMENT, void *);
static bool print_inhibited_state_case(pLIST_ELEMENT, void *);
static bool write_state_entry_fn_switch_case(pLIST_ELEMENT, void *);
static bool write_state_exit_fn_switch_case(pLIST_ELEMENT, void *);
static void print_state_entry_or_exit_fn_switch_case(pID_INFO, pITERATOR_CALLBACK_HELPER, ENTRY_OR_EXIT);
static void defineSubMachineInhibitor(pCMachineData, pMACHINE_INFO);
static void print_entry_or_exit_fn_signature(pID_INFO, pITERATOR_CALLBACK_HELPER, ENTRY_OR_EXIT);
static void print_entry_or_exit_fn_body(pITERATOR_CALLBACK_HELPER);
static bool print_event_cross_reference(pLIST_ELEMENT, void *);
static bool print_sub_machine_event_cross_reference(pLIST_ELEMENT, void *);
static void print_event_cross_reference_entry(char *, pITERATOR_CALLBACK_HELPER);
static void print_state_only_transition_fn_declaration_ars(pCMachineData, FILE *, char *);
static void print_transition_fn_declaration_are(pCMachineData, FILE *, char *);
static void print_state_only_transition_fn_declaration_are(pCMachineData, FILE *, char *);
static bool print_event_enum_member(pLIST_ELEMENT, void *);
static bool write_state_enum_member(pLIST_ELEMENT, void *);
static void print_state_enum_member(char *, pITERATOR_CALLBACK_HELPER);
static void print_shared_event_data_block_signature(FILE *, pCMachineData, pMACHINE_INFO, char *, bool);
static char* createHeaderCompilationGuard(char *);
static void writeHeaderPreamble(char *, FILE *, char *);
static void print_transition_function_body(FILE *, pCMachineData, char *);
static void print_user_transition_function_body(FILE *, pMACHINE_INFO);
static void print_state_entry_or_exit_manager_signature(pCMachineData, pMACHINE_INFO, ENTRY_OR_EXIT, DECLARE_OR_DEFINE);
static void print_native_prologue(pCMachineData, pMACHINE_INFO);
static void print_data_translator_fn_signature(FILE *, pCMachineData, pID_INFO, DECLARE_OR_DEFINE,bool*);
static void print_sub_machine_data_translator_fn_signature(FILE *, pCMachineData, pID_INFO, DECLARE_OR_DEFINE);
static void print_instance_selection_find(pCMachineData);
static void print_instance_selection_share(pCMachineData);
static bool print_doxygen_return_statement(pLIST_ELEMENT, void *);
static void print_event_data_manager_signature(pCMachineData, DECLARE_OR_DEFINE);
static void print_sub_machine_data_manager_signature(pCMachineData, DECLARE_OR_DEFINE);
static void print_event_data_manager_main_body(pCMachineData);
static bool write_event_data_manager_switch_case(pLIST_ELEMENT, void *);
static bool write_sub_machine_event_data_manager_switch_case(pLIST_ELEMENT, void *);
static void flesh_out_sub_machine_fn_typedef(FILE*,pCMachineData,pMACHINE_INFO,smfn_e);
static void define_sub_machine_fn_signature(smfn_e,pCMachineData);
static void define_sub_machine_fn(smfn_e,pCMachineData);

int initCMachine(pFSMOutputGenerator pfsmog, char *fileName)
{
	pFSMCOutputGenerator pfsmcog = (pFSMCOutputGenerator)pfsmog;

	return ((pfsmcog->pcmd = newCMachineData(fileName)) == NULL) ? 1 : 0;
}

int initCMachineFN(pFSMOutputGenerator pfsmog, char *fileName)
{
	pFSMCOutputGenerator pfsmcog = (pFSMCOutputGenerator)pfsmog;

	if ((pfsmcog->pcmd = newCMachineData(fileName)))
	{
		return 0;
	}

	return 1;

}

static char* createHeaderCompilationGuard(char *fn)
{
	char *cp, *cp1;

	cp1 = getFileNameNoDir(fn);

	if (cp1)
	{
		for (cp = cp1; *cp; cp++)

			/* capitalise things, and change the '.' or '-' to '_' */
			*cp = ((*cp == '.') || (*cp == '-')) ? '_' : (char)toupper(*cp);
	}

	return cp1;
}

static void writeHeaderPreamble(char *fn, FILE *file, char *docCmnt)
{
	char *cp = createHeaderCompilationGuard(fn);

	if (cp && file)
	{
		fprintf(file
				, "/**\n\t%s%s\n\n"
				, add_doxygen_blocks ? "@file " : ""
				, fn
			   );
		if (docCmnt)
		{
			fprintf(file
					, "\n"
				   );

			eat_initial_white_space(file, docCmnt, "\t");

			fprintf(file
					, "\n"
				   );
		}
		fprintf(file
				, "\t%sThis file automatically generated by FSMLang\n*/\n\n"
				, add_doxygen_blocks ? "@author " : ""
			   );

		fprintf(file, "#ifndef _%s_\n", cp);
		fprintf(file, "#define _%s_\n\n", cp);

	}

	CHECK_AND_FREE(cp);
}

void writeCFilePreambles(pFSMCOutputGenerator pfsmcog)
{
	CREATED_FILES cf;

	pCMachineData pcmd        = pfsmcog->pcmd;
	bool          error       = false;
	bool          sub_machine = (pfsmcog->parent_fsmcog != NULL);

	/* Open (almost) all files. */
	for (cf = cf_first; cf < cf_numCreatedFiles && !error; cf++)
	{
		if (!pcmd->file_name_array[cf])
		{
			continue;
		}

		/* An event data file is only needed for top-level machines having machine implemented translators. */
		if (cf == cf_eventDataH)
		{
			if (sub_machine
				|| (pcmd->pmi->translators_implemented_by_machine == 0)
				)
			{
				pcmd->eventDataHFile = pcmd->pubHFile;
				continue;
			}
		}

		/* When initializing for sub-machines, do not open a public header. */
		if ((cf == cf_pubH) && sub_machine) 
		{
			continue;
		}

		error = ((pcmd->file_array[cf] = openFile(pcmd->file_name_array[cf], "w")) == NULL);
	}

	/* Sub-machines do not have a public header. */
	if (sub_machine)
	{
		pcmd->pubHFile  = pcmd->hFile;
	}

	/* Sub-machines and top-level machines having no machine implemented translators do not use
	   a separate event data file.
	*/
	if (sub_machine
		|| (pcmd->pmi->translators_implemented_by_machine == 0)
		)
	{
		pcmd->eventDataHFile = pcmd->pubHFile;
	}

	if (error)
	{

		fprintf(stderr
				, "%s: Unable to open file %s\n"
				, me
				, pcmd->file_name_array[cf - 1]
			   );
	}
	else
	{

		for (cf = cf_first; cf < cf_numCreatedFiles; cf++)
		{
			if ((cf == cf_c)
				|| ((cf == cf_weakFunctionsC) && weak_fn_separate_file)
			   )
			{
				/* the source file */
				fprintf(pcmd->file_array[cf]
						, "/**\n\t%s%s\n\n"
						, add_doxygen_blocks ? "@file " : ""
						, pcmd->file_name_array[cf]
					   );
				if (add_doxygen_blocks
					&& pcmd->pmi->name->docCmnt
					&& (cf == cf_c)
				   )
				{
					fprintf(pcmd->file_array[cf]
							, "\n"
						   );
					eat_initial_white_space(pcmd->file_array[cf]
											, pcmd->pmi->name->docCmnt
											, "\t"
										   );
					fprintf(pcmd->file_array[cf]
							, "\n"
						   );
				}
				fprintf(pcmd->file_array[cf]
						, "\t%sThis file automatically generated by FSMLang\n*/\n\n"
						, add_doxygen_blocks ? "@author " : ""
					   );

				/* put the call to the header file into the source */
				fprintf(pcmd->file_array[cf]
						, "#include \"%s\"\n"
						, pcmd->hName
					   );

				fprintf(pcmd->file_array[cf], "#include <stddef.h>\n\n"
					   );


			}
			else
			{
				/* the header files */

				/* Skip the public header when it is the same as the private. */
				if ((cf == cf_pubH)
					&& (pcmd->file_array[cf_pubH] == pcmd->file_array[cf_h])
					)
				{
					continue;
				}

				/* Skip the event data header when it is the same as the public. */
				if ((cf == cf_eventDataH)
					&& (pcmd->file_array[cf_eventDataH] == pcmd->file_array[cf_pubH])
					)
				{
					continue;
				}

				if (!pcmd->file_array[cf])
				{
					continue;
				}

				writeHeaderPreamble(pcmd->file_name_array[cf]
									, pcmd->file_array[cf]
									, (add_doxygen_blocks
									   && pcmd->pmi->name->docCmnt
									   && (
										   (sub_machine && (cf == cf_h))
										   || (!sub_machine && (cf == cf_pubH))
										  )
									  )
									? pcmd->pmi->name->docCmnt
									: NULL
								   );

				if (sub_machine && cf == cf_h)
				{
					fprintf(pcmd->hFile
							, "#include \"%s\"\n"
							, pcmd->parent_pcmd->subMachineHName
						   );
				}
			}
		}

		if (sub_machine)
		{
			/* Put the call to the top-level header file into the header. */
			fprintf(pfsmcog->pcmd->hFile
					, "#include \"%s\"\n\n"
					, pfsmcog->top_level_fsmcog->pcmd->pubHName
				   );

			if (generate_instance)
			{
				fprintf(pfsmcog->pcmd->subMachineHFile
						, "#include \"%s\"\n\n"
						, pfsmcog->top_level_fsmcog->pcmd->pubHName
					   );
			}

			if (pfsmcog->pcmd->pmi->modFlags & mfTranslatorImplementing
				&& !pfsmcog->parent_fsmcog->parent_fsmcog
				)
			{
				fprintf(pfsmcog->pcmd->hFile
						, "#include \"%s\"\n"
						, pfsmcog->parent_fsmcog->pcmd->eventDataHName
						);
			}

		}
		else
		{
			/* include our public header */
			fprintf(pfsmcog->pcmd->hFile
					, "#include \"%s\"\n"
					, pfsmcog->pcmd->pubHName
				   );

			if (generate_instance)
			{
				fprintf(pfsmcog->pcmd->subMachineHFile
						, "#include \"%s\"\n"
						, pfsmcog->pcmd->pubHName
					   );
			}

			/* include our event header in our public header */
			fprintf(pfsmcog->pcmd->pubHFile
					, "#include \"%s\"\n"
					, pfsmcog->pcmd->eventsHName
				   );

			/* include the events data header, when appropriate */
			if (!pfsmcog->parent_fsmcog && (pfsmcog->pcmd->pmi->translators_implemented_by_machine > 0))
			{
				fprintf(pfsmcog->pcmd->pubHFile
						, "#include \"%s\"\n"
						, pfsmcog->pcmd->eventDataHName
					   );
			}
		}

	}

}

int initCSubMachine(pFSMOutputGenerator pfsmog, char *fileName)
{
	pFSMCOutputGenerator pfsmcog = (pFSMCOutputGenerator)pfsmog;

	if ((pfsmcog->pcmd = newCMachineData(fileName)))
	{

		/* Only data (not pointers to the writers) are passed around; 
		this gives the data block access to the parent.  writeCFilePreables
		uses parent_pcmd. */
		pfsmcog->pcmd->parent_pcmd = pfsmcog->parent_fsmcog->pcmd;

		/* The parent has encountered a sub-machine. This affects how
		the data block is destroyed.
		*/
		pfsmcog->parent_fsmcog->pcmd->a_sub_machine_was_encountered = true;

		return 0;
	}

	return 1;

}

int initCSubMachineFN(pFSMOutputGenerator pfsmog, char *fileName)
{
	pFSMCOutputGenerator pfsmcog = (pFSMCOutputGenerator)pfsmog;

	if ((pfsmcog->pcmd = newCMachineData(fileName)))
	{
		pfsmcog->pcmd->parent_pcmd = pfsmcog->parent_fsmcog->pcmd;
		return 0;
	}

	return 1;

}

void closeCMachine(pFSMOutputGenerator pfsmog, int how)
{
	pFSMCOutputGenerator pfsmcog = (pFSMCOutputGenerator)pfsmog;

	destroyCMachineData(pfsmcog->pcmd, how);
}

void closeCMachineFN(pFSMOutputGenerator pfsmog, int how)
{
	pFSMCOutputGenerator pfsmcog = (pFSMCOutputGenerator)pfsmog;

	FREE_AND_CLEAR(pfsmcog->pcmd->cName);
	FREE_AND_CLEAR(pfsmcog->pcmd->hName);

	(void)how;

}

void addEventCrossReference(pCMachineData pcmd, pMACHINE_INFO pmi, pITERATOR_CALLBACK_HELPER pich)
{

	if (pmi->external_event_designation_count > 0)
	{
		if (assignExternalEventValues(pmi) == false)
		{
			printf("warning: cannot print cross reference with external designations\n");
			return;
		}
	}

	fprintf(pich->ih.fout
			, "/*\n\tEvent Cross Reference:\n\n"
		   );

	unsigned event_count = 0;
	pich->ih.first       = true;
	pich->ih.counter0    = &event_count;
	pich->ih.pmi         = pmi;

	iterate_list(pmi->event_list, print_event_cross_reference, pich);

	if (
		!(pmi->modFlags & mfActionsReturnStates)
		&& !(pmi->modFlags & mfActionsReturnVoid)
	   )
	{
		print_event_cross_reference_entry("noEvent", pich);
	}

	print_event_cross_reference_entry("numEvents", pich);

	if (pmi->machine_list)
	{
		iterate_list(pmi->machine_list, print_sub_machine_event_cross_reference, pich);

		pich->ih.pmi = pmi;
		print_event_cross_reference_entry("numAllEvents", pich);
	}


	fprintf(pcmd->eventsHFile
			, "\n*/\n"
		   );

}

void standardConvenienceMacros(pFSMCOutputGenerator pfsmcog)
{
	pCMachineData pcmd = pfsmcog->pcmd;
	pMACHINE_INFO pmi  = pfsmcog->pcmd->pmi;

	FILE *fout = generate_instance ? pcmd->hFile : pcmd->pubHFile;

	ITERATOR_CALLBACK_HELPER   ich = {
		.ih = {
			.first     = false
			, .fout    = pcmd->hFile
			, .pmi     = pmi
		}, .pcmd    = pcmd
	};

	fprintf(convenience_macros_in_public_header
			? pcmd->pubHFile
			: pcmd->hFile
			, "#undef UFMN\n#define UFMN(A) %s_##A\n"
			, ufMachineName(pcmd)
		   );

	fprintf(convenience_macros_in_public_header
			? pcmd->pubHFile
			: pcmd->hFile
			, "#undef THIS\n#define THIS(A) %s_##A\n"
			, fqMachineName(pcmd)
		   );

	char *cp = NULL;
	fprintf(pcmd->pubHFile
			, "#undef STATE\n#define STATE(A) %s\n"
			, stateEnumMemberPmi("##A", pmi, &cp)
		   );
	CHECK_AND_FREE(cp);

	if (pmi->machine_list)
	{
		fprintf(pcmd->pubHFile
				, "#ifndef %s\n#define %s(A) %s_##A\n#endif\n"
				, fsmType(pcmd)
				, fsmType(pcmd)
				, machineName(pcmd)
			   );

		ich.ih.fout = pcmd->pubHFile;
		iterate_list(pmi->machine_list, print_event_macro, &ich);
		ich.ih.fout = pcmd->hFile;

	}

	fprintf(pcmd->pubHFile
			, "#undef ACTION_RETURN_TYPE\n#define ACTION_RETURN_TYPE %s\n"
			, actionReturnType(pcmd)
		   );

	fprintf(pcmd->pubHFile
			, "#undef TRANSLATOR_RETURN_TYPE\n#define TRANSLATOR_RETURN_TYPE %s\n"
			, translatorReturnType(pcmd)
		   );

	fprintf(fout
			, "#undef FSM_TYPE_PTR\n#define FSM_TYPE_PTR p%s\n"
			, fsmType(pcmd)
		   );

	if (pmi->data)
	{
		fprintf(fout
				, "#undef FSM_DATA_PTR\n#define FSM_DATA_PTR p%s\n"
				, fsmDataType(pcmd)
			   );
	}

	fprintf(fout
			, "#undef DECLARE_INSTANCE\n#define DECLARE_INSTANCE(A) FSM_TYPE_PTR A = (FSM_TYPE_PTR) pfsm\n"
		   );

	fprintf(convenience_macros_in_public_header
			? pcmd->pubHFile
			: pcmd->hFile
			, "#undef DECLARE_TR_FN_RET_VAR\n#define DECLARE_TR_FN_RET_VAR(A, B)"
			" %s A = STATE(B)\n"
			, stateType(pcmd)
		   );

	fprintf(convenience_macros_in_public_header
			? pcmd->pubHFile
			: pcmd->hFile
			, "#undef RETURN_STATE\n#define RETURN_STATE(A, B) A = STATE(B)\n"
		   );

	fprintf(convenience_macros_in_public_header
			? pcmd->pubHFile
			: pcmd->hFile
			, "#undef TR_FN_RETURN_TYPE\n#define TR_FN_RETURN_TYPE %s\n"
			,  stateType(pcmd)
		   );

}

void standardTransitionFnTypedef(pFSMCOutputGenerator pfsmcog)
{
	pCMachineData pcmd = pfsmcog->pcmd;
	pMACHINE_INFO pmi  = pfsmcog->pcmd->pmi;

	if (pmi->transition_fn_list->count)
	{
		fprintf(generate_instance ? pcmd->hFile : pcmd->pubHFile
				, "typedef %s (*%s)(p%s,%s);\n\n"
				, stateType(pcmd)
				, transitionFnType(pcmd)
				, fsmType(pcmd)
				, eventType(pcmd)
			   );
	}
}

void commonHeaderStart(pFSMCOutputGenerator pfsmcog
					   , bool add_numStates
					  )
{
	pCMachineData pcmd = pfsmcog->pcmd;
	pMACHINE_INFO pmi  = pfsmcog->pcmd->pmi;

	FILE *fout = generate_instance ? pcmd->hFile : pcmd->pubHFile;

	ITERATOR_CALLBACK_HELPER   ich = {
		.ih = {
			.first     = false
			, .fout    = pcmd->hFile
			, .pmi     = pmi
		}, .pcmd    = pcmd
	};

	/* put the native code segment out to relevant headers */
	if (pmi->native_prologue) print_native_prologue(pcmd, pmi);

	fprintf(pcmd->hFile
			, "\n#ifdef %s_DEBUG\n"
			, short_dbg_names ? ucMachineName(pcmd) : ucfqMachineName(pcmd)
		   );
	fprintf(pcmd->hFile, "#include <stdio.h>\n");
	fprintf(pcmd->hFile, "#include <stdlib.h>\n");
	fprintf(pcmd->hFile, "#endif\n\n");

	if (pmi->has_single_pai_events || (pmi->submachine_inhibitor_count > 0))
	{
		fprintf(pcmd->hFile, "#include <stdbool.h>\n");
	}

	fprintf(pcmd->pubHFile
			, "#define FSM_VERSION \"%s\"\n\n"
			, rev_string
		   );

	if (core_logging_only)
	{
		fprintf(pcmd->hFile, "#ifndef NON_CORE_DEBUG_PRINTF\n#define NON_CORE_DEBUG_PRINTF(...) \n#endif\n\n");
	}

	fprintf(convenience_macros_in_public_header
			? pcmd->pubHFile
			: pcmd->hFile
			, "#ifndef NO_CONVENIENCE_MACROS\n"
		   );

	pfsmcog->wconvenience_macros(pfsmcog);

	// This closes the NO_CONVENIENCE_MACROS block
	fprintf(convenience_macros_in_public_header
			? pcmd->pubHFile
			: pcmd->hFile
			, "#endif\n"
		   );

	if (generate_instance)
	{
		//Create the instance enumeration
		fprintf(pcmd->pubHFile
				, "\ntypedef enum {\n"
			   );
		for (unsigned instance = 0; instance < num_instances; instance++)
		{
			fprintf(pcmd->pubHFile
					, "\t%s%s_instance_%u\n"
					, instance ? ", " : "  "
					, machineName(pcmd)
					, instance
				   );
		}
		fprintf(pcmd->pubHFile
				, "\t, %s_numInstances\n"
				, machineName(pcmd)
			   );
		fprintf(pcmd->pubHFile
				, "} %s;\n\n"
				, instanceType(pcmd)
			   );
	}

	fprintf(pcmd->pubHFile, "\n");

	if (add_event_cross_reference)
	{
		ich.ih.fout = pcmd->eventsHFile;
		addEventCrossReference(pcmd, pmi, &ich);
		ich.ih.fout = pcmd->hFile;
	}

	/* put the event enum into the header file */
	fprintf(pcmd->eventsHFile
			, "typedef enum %s {\n"
			, eventType(pcmd)
		   );

	if (pmi->external_event_designation_count > 0)
	{
		if (assignExternalEventValues(pmi) == false)
		{
			fprintf(stderr
					, "Warning: Ignoring external event designations\n"
				   );
		}
	}


	ich.ih.first = true;
	ich.ih.fout = pcmd->eventsHFile;
	iterate_list(pmi->event_list, print_event_enum_member, &ich);
	ich.ih.fout = pcmd->hFile;

	if (!(pmi->modFlags & ACTIONS_RETURN_FLAGS))
	{
		if (add_doxygen_blocks)
		{
			print_doc_cmnt_as_doxygen_block(pcmd->eventsHFile
											, "noEvent signals the "
											"completion of event processing."
											, true
										   );
		}
		fprintf(pcmd->eventsHFile
				, "\t, %s_noEvent\n"
				, machineName(pcmd)
			   );
	}

	fprintf(pcmd->eventsHFile
			, "\t, %s_numEvents"
			, machineName(pcmd)
		   );
	if (assignExternalEventValues(pmi))
	{
		fprintf(pcmd->eventsHFile
				, " = %u"
				, pmi->event_list->count
			   );
	}
	fprintf(pcmd->eventsHFile, "\n");

	if (pmi->machine_list)
	{
		ich.ih.fout = pcmd->eventsHFile;
		iterate_list(pmi->machine_list, print_sub_machine_events, &ich);
		ich.ih.fout = pcmd->hFile;
	}

	fprintf(pcmd->eventsHFile
			, "\t, %s_numAllEvents"
			, machineName(pcmd)
		   );

	fprintf(pcmd->eventsHFile
			, pmi->machine_list ? "%s\n" : " = %s_numEvents\n"
			, pmi->machine_list ? ""     : machineName(pcmd)
		   );

	fprintf(pcmd->eventsHFile
			, "}%s %s, *p%s;\n\n"
			, compact_action_array ? "__attribute__((__packed__)) " : " "
			, eventType(pcmd)
			, eventType(pcmd)
		   );

	/* if we have user data on some events, declare the event structure */
	if (pmi->data_block_count)
	{
		initialize_data_types_array(pcmd);

		ich.ih.pmi = pmi;
		ich.ih.fout = pcmd->eventDataHFile;
		iterate_list(pmi->event_list, declare_event_user_data_structs, &ich);

		/* create the union of pointers */
		fprintf(pcmd->eventDataHFile
				, "typedef union {\n"
			   );

		iterate_list(pmi->event_list, declare_event_user_data_union_mbrs, &ich);

		fprintf(pcmd->eventDataHFile
				, "} %s, *p%s;\n\n"
				, machine_event_data_type(pcmd)
				, machine_event_data_type(pcmd)
			   );

		/* create the event struct */
		fprintf(pcmd->eventDataHFile
				, "typedef struct {\n\t%s_EVENT_ENUM event;\n\t%s event_data;\n} %s_EVENT, *p%s_EVENT;\n\n"
				, fsmType(pcmd)
				, machine_event_data_type(pcmd)
				, fsmType(pcmd)
				, fsmType(pcmd)
			   );
		ich.ih.fout = pcmd->hFile;
	}

	if (generate_instance && generate_run_function)
	{
		if (num_instances == 1)
		{
			fprintf(pcmd->pubHFile, "\nvoid run_%s(%s);\n\n"
					, machineName(pcmd)
					, fsmFnEventType(pcmd)
				   );
		}
		else
		{
			for (unsigned instance = 0; instance < num_instances; instance++)
			{
				fprintf(pcmd->pubHFile, "\nvoid run_%s_instance%u(%s);\n"
						, machineName(pcmd)
						, instance
						, fsmFnEventType(pcmd)
					   );
			}
			fprintf(pcmd->pubHFile, "\n");
		}
	}

	fprintf(pcmd->hFile
			, "\n#ifdef %s_DEBUG\n"
			, short_dbg_names ? ucMachineName(pcmd) : ucfqMachineName(pcmd)
		   );
	fprintf(pcmd->hFile
			, "extern char *%s_EVENT_NAMES[];\n"
			, ucMachineName(pcmd)
		   );
	fprintf(pcmd->hFile
			, "extern char *%s_STATE_NAMES[];\n"
			, ucMachineName(pcmd)
		   );
	fprintf(pcmd->hFile, "#endif\n\n");

	/* put the state enum into the header file */
	fprintf(generate_instance ? pcmd->hFile : pcmd->pubHFile
			, "typedef enum {\n"
		   );

	ich.ih.first = true;
	ich.ih.pmi   = pmi;
	ich.ih.fout = generate_instance ? pcmd->hFile : pcmd->pubHFile;

	iterate_list(pmi->state_list, write_state_enum_member, &ich);

	/*
	  Though not a state, this needs have a value
		different from any state. Moreover, it could
		be said to bear the same relation to states
		as noEvent does to events.
	*/
	if (pmi->modFlags & mfActionsReturnStates)
	{
		if (add_doxygen_blocks)
		{
			print_doc_cmnt_as_doxygen_block(ich.ih.fout
											, "This is not a real state, but needs to be"
											" in the state enumeration."
											, true
										   );
		}
		print_state_enum_member("noTransition", &ich);
	}

	if (add_numStates)
	{
		print_state_enum_member("numStates", &ich);
	}

	ich.ih.fout = pcmd->hFile;


	fprintf(generate_instance ? pcmd->hFile : pcmd->pubHFile
			, "}%s %s;\n\n"
			, compact_action_array ? " __attribute__((__packed__))" : " "
			, stateType(pcmd)
		   );

	/* Put the data struct typedef into the header file. */
	if (pmi->data)
	{
		fprintf(pmi->machine_list
				? (generate_instance
				   ? pcmd->subMachineHFile
				   : fout
				  )
				: fout
				, "typedef struct _%s_data_struct_ %s, *p%s;\n"
				, generate_instance ? machineName(pcmd) : fqMachineName(pcmd)
				, fsmDataType(pcmd)
				, fsmDataType(pcmd)
			   );
	}

	/* put the machine struct typedef into the header */
	if (generate_instance)
	{
		fprintf(pcmd->pubHFile
				, "typedef struct _%s_struct_ *p%s;\n"
				, generate_instance ? machineName(pcmd) : fqMachineName(pcmd)
				, fsmType(pcmd)
			   );

		fprintf(pcmd->hFile
				, "typedef struct _%s_struct_ %s;\n"
				, generate_instance ? machineName(pcmd) : fqMachineName(pcmd)
				, fsmType(pcmd)
			   );
	}
	else
	{
		fprintf(pcmd->pubHFile
				, "typedef struct _%s_struct_ %s, *p%s;\n"
				, generate_instance ? machineName(pcmd) : fqMachineName(pcmd)
				, fsmType(pcmd)
				, fsmType(pcmd)
			   );
	}

	if (generate_instance && (num_instances == 1))
	{
		fprintf(pcmd->pubHFile
				, "extern p%s p%s;\n\n"
				, fsmType(pcmd)
				, machineName(pcmd)
			   );
	}

	/* put the action function typedef into the header */
	fprintf(generate_instance ? pcmd->hFile : pcmd->pubHFile
			, "typedef %s (*%s)(p%s);\n\n"
			, actionReturnType(pcmd)
			, actionFnType(pcmd)
			, fsmType(pcmd)
		   );

	/* typedef transition functions, if we have any */
	pfsmcog->wtransition_fn_typedef(pfsmcog);

	/* typedef the FSM function */
	fprintf(generate_instance ? pcmd->hFile : pcmd->pubHFile
			, "typedef void (*%s)(p%s,%s);\n\n"
			, fsmFnType(pcmd)
			, fsmType(pcmd)
			, fsmFnEventType(pcmd)
		   );

	/* declare the fsm function */
	fprintf(generate_instance ? pcmd->hFile : pcmd->pubHFile
			, "void %sFSM(p%s,%s);\n\n"
			, generate_instance ? machineName(pcmd) : fqMachineName(pcmd)
			, fsmType(pcmd)
			, fsmFnEventType(pcmd)
		   );

	if (pmi->machine_list)
	{
		/* The sub-machine header will hold things needed by the private header. */
		fprintf(pcmd->hFile
				, "#include \"%s\"\n"
				, pcmd->subMachineHName
			   );

		printSubMachinesDeclarations(pcmd, pmi);
		declare_artifact_implementing_machine_run_functions(pcmd);
		declare_needed_event_sharing_functions(pfsmcog);
	}

	/* put the data structure definition into the header */
	if (pmi->data)
	{
		/* Which header depends on whether we have sub-machines. */
		fprintf(pmi->machine_list
				? generate_instance ? pcmd->subMachineHFile : fout
				: fout
				, "\nstruct _%s_data_struct_ {\n"
				, generate_instance ? machineName(pcmd) : fqMachineName(pcmd)
			   );

		ich.ih.tab_level = 1;
		ich.ih.fout      = pmi->machine_list
			? generate_instance ? pcmd->subMachineHFile : fout
			: fout
		;
		iterate_list(pmi->data, print_data_field, &ich);

		fprintf(pmi->machine_list
				? generate_instance ? pcmd->subMachineHFile : fout
				: fout
				, "};\n\n"
			   );
	}

}

void commonHeaderEnd(pFSMCOutputGenerator pfsmcog, bool needNoOp)
{
	pCMachineData pcmd = pfsmcog->pcmd;
	pMACHINE_INFO pmi  = pfsmcog->pcmd->pmi;

	FSMLANG_DEVELOP_PRINTF(pcmd->hFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	ITERATOR_CALLBACK_HELPER ich = { 0 };

	ich.pcmd      = pcmd;
	ich.ih.pmi       = pmi;
	ich.needNoOp  = needNoOp;

	/* declare the action functions themselves */
	iterate_list(pmi->action_list, declare_action_function, &ich);

	if (empty_cell_fn)
	{
		print_action_function_declaration(pcmd, empty_cell_fn);
	}

	/* declare the dummy, or no op action */
	if (needNoOp)
	{
		print_action_function_declaration(pcmd, "noAction");
	}

	fprintf(pcmd->hFile
			, "\n"
		   );

	/* declare any machine transition function */
	if (pmi->machineTransition)
	{
		if (add_doxygen_blocks && pmi->machineTransition->docCmnt)
		{
			print_doc_cmnt_as_doxygen_block(pcmd->hFile
											, pmi->machineTransition->docCmnt
											, true
										   );
		}
		fprintf(pcmd->hFile
				, "void %s_%s(p%s%s,%s%s);\n\n"
				, ufMachineName(pcmd)
				, pmi->machineTransition->name
				, fsmType(pcmd)
				, add_doxygen_blocks ? " pfsm /**< Pointer to FSM instance.*/" : ""
				, stateType(pcmd)
				, add_doxygen_blocks ? " s /**< The state to which the machine is transitioning.*/" : ""
			   );
	}


	/* declare any transition functions */
	if (pmi->modFlags & mfActionsReturnStates)
	{
		if (pmi->transition_fn_list->count)
		{
			iterate_list(pmi->transition_fn_list
						 , declare_transition_fn_ars
						 , &ich
						);

			iterate_list(pmi->transition_list
						 , declare_state_only_transition_functions_ars
						 , &ich
						);

			print_transition_fn_declaration_ars(pcmd, pcmd->hFile, "noTransitionFn");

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

			iterate_list(pmi->transition_list
						 , declare_state_only_transition_functions_are
						 , &ich
						);

			print_transition_fn_declaration_are(pcmd
												, pcmd->hFile
												, "noTransitionFn"
											   );
		}

		fprintf(pcmd->hFile, "\n");

	}

	/* declare any entry or exit functions */
	if (pmi->states_with_entry_fns_count || pmi->states_with_exit_fns_count)
	{
		iterate_list(pmi->state_list, declare_state_entry_and_exit_functions, &ich);
		fprintf(pcmd->hFile, "\n");
	}

	/* declare needed data translators */
	if (pmi->data_block_count)
	{
		/* for top-level machines */
		iterate_list(pmi->event_list
					 , declare_data_translator_functions
					 , &ich
					);
		fprintf(pcmd->hFile, "\n");
	}
	else if (pmi->parent)
	{
		/* for sub-machines */
		iterate_list(pmi->event_list
					 , sub_machine_declare_data_translator_functions
					 , &ich
					);
	}

	/* put the native_epilogue code segment out to relevant headers */
	if (pmi->native_epilogue) print_native_epilogue(pcmd, pmi);

}

void generateRunFunction(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	if (num_instances == 1)
	{
		fprintf(pcmd->cFile
				, "void run_%s(%s e)\n{\n"
				, pmi->name->name
				, fsmFnEventType(pcmd)
			   );

		fprintf(pcmd->cFile
				, "\tif (p%s)\n\t{\n\t\tp%s->fsm(p%s,e);\n\t}\n}\n\n"
				, pmi->name->name
				, pmi->name->name
				, pmi->name->name
			   );
	}
	else
	{
		for (unsigned instance = 0; instance < num_instances; instance++)
		{
			fprintf(pcmd->cFile
					, "void run_%s_instance%u(%s e)\n{\n"
					, pmi->name->name
					, instance
					, fsmFnEventType(pcmd)
				   );

			fprintf(pcmd->cFile
					, "\tp%s p%s = &%s_INSTANCE%u;\n\t\tp%s->fsm(p%s,e);\n}\n\n"
					, fsmType(pcmd)
					, pmi->name->name
					, pmi->name->name
					, instance
					, pmi->name->name
					, pmi->name->name
				   );
		}
	}
}

void generateInstance(pCMachineData pcmd
					  , pMACHINE_INFO pmi
					  , char *arrayFieldName
					  , char *arrayName
					  , bool arrayFieldIsArray
					 )
{
	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	unsigned instance;

	for (instance = 0; instance < num_instances; instance++)
	{
		if (pmi->data)
		{
			if (num_instances > 1)
			{
				fprintf(pcmd->cFile
						, "#ifndef INIT_FSM_DATA%u\n#error INIT_FSM_DATA%u must be defined\n#endif\n\n"
						, instance
						, instance
					   );
			}
			else
			{
				fprintf(pcmd->cFile
						, "#ifndef INIT_FSM_DATA\n#error INIT_FSM_DATA must be defined\n#endif\n\n"
					   );
			}
		}

	}

	/* instantiate the machine(s) and (perhaps) a pointer to 
	the singleton */
	/* the (empty) data struct and the state */


	for (instance = 0; instance < num_instances; instance++)
	{
		fprintf(pcmd->cFile
				, "static %s %s_INSTANCE%u = {\n"
				, fsmType(pcmd)
				, machineName(pcmd)
				, instance
			   );

		fprintf(pcmd->cFile
				, "\t.state = %s_%s\n"
				, machineName(pcmd)
				, stateNameByIndex(pmi, 0)
			   );

		fprintf(pcmd->cFile
				, "\t, .event = THIS(%s)\n"
				, eventNameByIndex(pmi, 0)
			   );

		if (arrayFieldName != NULL)
		{
			if (arrayFieldIsArray)
			{
				fprintf(pcmd->cFile
						, "\t, .%s = &%s_%s_array\n"
						, arrayFieldName
						, machineName(pcmd)
						, arrayName
					   );
			}
			else
			{
				fprintf(pcmd->cFile
						, "\t, .%s = %s_stateFn\n"
						, arrayFieldName
						, arrayName
					   );
			}
		}

		if (pmi->machine_list)
		{
			fprintf(pcmd->cFile
					, "\t, .subMachineArray = &%s_sub_fsm_if_array\n"
					, machineName(pcmd)
				   );
		}

		if (pmi->data)
		{
			if (num_instances > 1)
			{
				fprintf(pcmd->cFile
						, "\t, .data = INIT_FSM_DATA%u\n"
						, instance
					   );
			}
			else
			{
				fprintf(pcmd->cFile
						, "\t, .data = INIT_FSM_DATA\n"
					   );
			}
		}

		fprintf(pcmd->cFile
				, "\t, .instance = %u\n"
				, instance
			   );

		fprintf(pcmd->cFile
				, "\t, .fsm = %sFSM\n\t};\n"
				, machineName(pcmd)
			   );
	}

	if ((pmi->parent != NULL)
		|| (pmi->states_implemented_by_machine)
		)
	{

		fprintf(pcmd->cFile
				, "static void * const %s_INSTANCES[%s_numInstances] = {\n"
				, machineName(pcmd)
				, uaMachineName(pcmd)
			   );
		for (instance = 0; instance < num_instances; instance++)
		{
			fprintf(pcmd->cFile
					, "\t%s &%s_INSTANCE%u\n"
					, instance ? "," : " "
					, machineName(pcmd)
					, instance
				   );
		}
		fprintf(pcmd->cFile
				, "};\n"
			   );

	}

	if ((1 == num_instances) && (pmi->parent == NULL))
	{
		fprintf(pcmd->cFile
				, "\np%s p%s = (p%s) &%s_INSTANCE0;\n\n"
				, fsmType(pcmd)
				, machineName(pcmd)
				, fsmType(pcmd)
				, machineName(pcmd)
			   );
	}

}

/**
 * Write a macro which will instantiate a machine.
 * 
 * @author Steven Stanton (10/1/2025)
 * 
 * @param pcmd           Pointer to the writer's data.
 * @param pmi            Pointer to the machine's data.
 * @param arrayFieldName The name of the array field.
 * @param arrayName      The name of the array.
 */
void generateInstanceMacro(pCMachineData pcmd
						   , pMACHINE_INFO pmi
						   , char *arrayFieldName
						   , char *arrayName
						   , bool arrayFieldIsArray
						  )
{
	FSMLANG_DEVELOP_PRINTF(pcmd->pubHFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	char *cp;

	if (pmi->machine_list)
	{
		fprintf(pcmd->pubHFile
				, "\n#include \"%s\"\n"
				, pcmd->instanceMacrosHName
			   );
	}

	fprintf(pcmd->pubHFile
			, "#define %s_INSTANCE(A%s"
			, ucfqMachineName(pcmd)
			, pmi->data ? ", B" : ""
		   );

	// We need a parameter for each sub-machine having data.
	iterate_list(pmi->machine_list
				 , possibly_add_macro_parameter
				 , pcmd
				);

	fprintf(pcmd->pubHFile
			, ")\\\n"
		   );

	/* Forward declare our pointer so that sub-machines can reference it. */
	fprintf(pcmd->pubHFile
			, "static %s A;\\\n"
			, fsmType(pcmd)
		   );

	// we need to invoke each sub-machine macro
	iterate_list(pmi->machine_list
				 , possibly_invoke_sub_machine_macro
				 , pcmd
				);

	// we need to create an array of the pointers to these machines
	if (pmi->machine_list)
	{
		fprintf(pcmd->pubHFile
				, "void * const A##_%s_sma[%s_numSubMachines] = {\\\n"
				, nuMachineName(pcmd)
				, fqMachineName(pcmd)
			   );

		iterate_list(pmi->machine_list
					 , print_pointers_to_sub_machines
					 , pcmd
					);

		fprintf(pcmd->pubHFile
				, "};\\\n"
			   );

	}

	fprintf(pcmd->pubHFile
			, "static %s A = {\\\n"
			, fsmType(pcmd)
		   );
	fprintf(pcmd->pubHFile
			, "\t.state = %s\\\n"
			, stateEnumMemberPmi(stateNameByIndex(pmi, 0), pmi, &cp)
		   );
	CHECK_AND_FREE(cp);

	fprintf(pcmd->pubHFile
			, "\t, .event = %s_%s\\\n"
			, fqMachineName(pcmd)
			, eventNameByIndex(pmi, 0)
		   );

	if (arrayFieldName != NULL)
	{
		if (arrayFieldIsArray)
		{
			fprintf(pcmd->pubHFile
					, "\t, .%s = &%s_%s_array\\\n"
					, arrayFieldName
					, fqMachineName(pcmd)
					, arrayName
				   );
		}
		else
		{
			fprintf(pcmd->pubHFile
					, "\t, .%s = %s_stateFn\\\n"
					, arrayFieldName
					, arrayName
				   );
		}
	}

	fprintf(pcmd->pubHFile
			, "\t, .fsm = %sFSM\\\n"
			, fqMachineName(pcmd)
		   );

	if (pmi->machine_list)
	{
		fprintf(pcmd->pubHFile
				, "\t, .subMachineArray = &%s_sub_fsm_if_array\\\n"
				, machineName(pcmd)
			   );
		fprintf(pcmd->pubHFile
				, "\t, .subMachines = &A##_%s_sma\\\n"
				, nuMachineName(pcmd)
			   );
	}

	if (pmi->data)
	{
		fprintf(pcmd->pubHFile
				, "\t, .data = B\\\n"
			   );
	}

	fprintf(pcmd->pubHFile
			, "};\\\n\\\n"
		   );
	fprintf(pcmd->pubHFile
			, "static p%s p##A = &(A)\n\n"
			, fsmType(pcmd)
		   );
}

/**
 * Generate a macro that will create a sub-machine.
 * 
 * @author Steven Stanton (10/13/2025)
 * 
 * @param pcmd           Pointer to the writer's data.
 * @param pmi            Pointer to the machine's data.
 * @param arrayFieldName The name of the array field.
 * @param arrayName      The name of the array.
 */
void generateSubMachineInstanceMacro(pCMachineData pcmd
									 , pMACHINE_INFO pmi
									 , char *arrayFieldName
									 , char *arrayName
									 , bool arrayFieldIsArray
									)
{
	FSMLANG_DEVELOP_PRINTF(pcmd->parent_pcmd->instanceMacrosHFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	char *cp;

	if (pmi->machine_list)
	{
		fprintf(pcmd->parent_pcmd->instanceMacrosHFile
				, "#include \"%s\"\n"
				, pcmd->instanceMacrosHName
			   );
	}

	fprintf(pcmd->parent_pcmd->instanceMacrosHFile
			, "#define NO_CONVENIENCE_MACROS\n#include \"%s\"\n#undef NO_CONVENIENCE_MACROS\n"
			, pcmd->hName
		   );

	fprintf(pcmd->parent_pcmd->instanceMacrosHFile
			, "#define %s_INSTANCE(A%s%s"
			, ucfqMachineName(pcmd)
			, pmi->parent->states_implemented_by_machine ? ", PARENT_PTR" : ""
			, pmi->data ? ", B" : ""
		   );

	// We need a parameter for each sub-machine having data.
	iterate_list(pmi->machine_list
				 , possibly_add_macro_parameter
				 , pcmd
				);

	fprintf(pcmd->parent_pcmd->instanceMacrosHFile
			, ")\\\n"
		   );

	// we need to invoke each sub-machine macro
	iterate_list(pmi->machine_list
				 , possibly_invoke_sub_machine_macro
				 , pcmd
				);

	// we need to create an array of the pointers to any sub machines
	if (pmi->machine_list)
	{
		fprintf(pcmd->parent_pcmd->instanceMacrosHFile
				, "void * const A##_%s##_sma[%s_numSubMachines] = {\\\n"
				, nuMachineName(pcmd)
				, fqMachineName(pcmd)
			   );

		iterate_list(pmi->machine_list
					 , print_pointers_to_sub_machines
					 , pcmd
					);

		fprintf(pcmd->parent_pcmd->instanceMacrosHFile
				, "};\\\n"
			   );

	}

	fprintf(pcmd->parent_pcmd->instanceMacrosHFile
			, "static %s A##_%s = {\\\n"
			, fsmType(pcmd)
			, nuMachineName(pcmd)
		   );
	fprintf(pcmd->parent_pcmd->instanceMacrosHFile
			, "\t.state = %s\\\n"
			, stateEnumMemberPmi(stateNameByIndex(pmi, 0), pmi, &cp)
		   );
	CHECK_AND_FREE(cp);

	if (pcmd->parent_pcmd->pmi->states_implemented_by_machine)
	{
		fprintf(pcmd->parent_pcmd->instanceMacrosHFile
				, "\t, .parent = (p%s) (PARENT_PTR)\\\n"
				, fsmType(pcmd->parent_pcmd)
				);
	}

	fprintf(pcmd->parent_pcmd->instanceMacrosHFile
			, "\t, .event = %s_%s\\\n"
			, fqMachineName(pcmd)
			, eventNameByIndex(pmi, 0)
		   );

	if (arrayFieldName != NULL)
	{
		if (arrayFieldIsArray)
		{
			fprintf(pcmd->parent_pcmd->instanceMacrosHFile
					, "\t, .%s = &%s_%s_array\\\n"
					, arrayFieldName
					, fqMachineName(pcmd)
					, arrayName
				   );
		}
		else
		{
			fprintf(pcmd->parent_pcmd->instanceMacrosHFile
					, "\t, .%s = %s_stateFn\\\n"
					, arrayFieldName
					, arrayName
				   );
		}
	}

	fprintf(pcmd->parent_pcmd->instanceMacrosHFile
			, "\t, .fsm = %sFSM\\\n"
			, fqMachineName(pcmd)
		   );

	if (pmi->machine_list)
	{
		fprintf(pcmd->parent_pcmd->instanceMacrosHFile
				, "\t, .subMachineArray = &%s_sub_fsm_if_array\\\n"
				, machineName(pcmd)
			   );
		fprintf(pcmd->parent_pcmd->instanceMacrosHFile
				, "\t, .subMachines = &A##_%s_sma\\\n"
				, nuMachineName(pcmd)
			   );
	}

	if (pmi->data)
	{
		fprintf(pcmd->parent_pcmd->instanceMacrosHFile
				, "\t, .data = B\\\n"
			   );
	}

	fprintf(pcmd->parent_pcmd->instanceMacrosHFile
			, "};\\\n\\\n"
		   );
	fprintf(pcmd->parent_pcmd->instanceMacrosHFile
			, "static const p%s p##A##_%s = &(A##_%s);\n\n"
			, fsmType(pcmd)
			, nuMachineName(pcmd)
			, nuMachineName(pcmd)
		   );
}

void defineWeakActionFunctionStubs(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	ITERATOR_CALLBACK_HELPER ich = { 0 };

	ich.pcmd      = pcmd;
	ich.ih.pmi    = pmi;
	ich.ih.fout   = weak_fn_separate_file
		? pcmd->weakFunctionsCFile
		: pcmd->cFile
	;

	iterate_list(pmi->action_list
				 , define_weak_action_function
				 , &ich
				);
}

void defineWeakNoActionFunctionStubs(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	ITERATOR_HELPER ih;

	ih.fout = weak_fn_separate_file
		? pcmd->weakFunctionsCFile
		: pcmd->cFile
	;

	print_weak_action_function_body_omitting_return_statement("noAction", &ih);

	if (!(pcmd->pmi->modFlags & mfActionsReturnVoid))
	{
		fprintf(ih.fout
				, "\treturn %s;"
				, pmi->modFlags & mfActionsReturnStates
				? "STATE(noTransition)"
				: "THIS(noEvent)"
			   );
	}

	fprintf(ih.fout
			, "\n}\n\n"
		   );
}

void defineWeakStateEntryAndExitFunctionStubs(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	ITERATOR_CALLBACK_HELPER ich = { 0 };

	ich.ih.pmi  = pmi;
	ich.pcmd    = pcmd;
	ich.ih.fout = weak_fn_separate_file
		? pcmd->weakFunctionsCFile
		: pcmd->cFile
	;

	if (pmi->states_with_entry_fns_count
		|| pmi->states_with_exit_fns_count
	   )
	{
		iterate_list(pmi->state_list
					 , define_state_entry_and_exit_functions
					 , &ich
					);
	}

}

void defineWeakUserTransitionFns(pFSMCOutputGenerator pfsmcog)
{
	ITERATOR_CALLBACK_HELPER ich = { 0 };

	ich.pcmd      = pfsmcog->pcmd;
	ich.ih.pmi    = pfsmcog->pcmd->pmi;
	ich.ih.fout   = weak_fn_separate_file
		? pfsmcog->pcmd->weakFunctionsCFile
		: pfsmcog->pcmd->cFile
	;

	iterate_list(pfsmcog->pcmd->pmi->transition_fn_list
				 , define_weak_user_transition_function
				 , &ich
				);
}

static bool define_weak_user_transition_function(pLIST_ELEMENT pelem, void *data)
{
	pID_INFO          ptransitionFn = (pID_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich          = (pITERATOR_CALLBACK_HELPER)data;

	print_transition_function_signature(pich->ih.fout
										, pich->pcmd
										, ""
										, ptransitionFn->name
										, true
									   );

	print_user_transition_function_body(pich->ih.fout, pich->ih.pmi);

	return false;
}

void print_transition_function_signature(FILE *fout, pCMachineData pcmd, char *name_prefix, char *name, bool define)
{
	FSMLANG_DEVELOP_PRINTF(fout, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	fprintf(fout
			, "\nTR_FN_RETURN_TYPE __attribute__((weak)) %s_%s%s(FSM_TYPE_PTR%s%s%s%s)%s\n"
			, fqMachineName(pcmd)
			, name_prefix ? name_prefix : ""
			, name
			, define ? " pfsm" : ""
			, (pcmd->pmi->modFlags & mfActionsReturnStates) ? "" : ","
			, (pcmd->pmi->modFlags & mfActionsReturnStates) ? "" : eventType(pcmd)
			, (pcmd->pmi->modFlags & mfActionsReturnStates) ? "" : " e"
			, define ? "\n{" : ";"
		   );
}

static void print_transition_function_body(FILE *fout, pCMachineData pcmd, char *name)
{
	FSMLANG_DEVELOP_PRINTF(fout, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	fprintf(fout
			, "%s\t(void) pfsm;\n\n\t%s(\"weak: %%s\", __func__);\n"
			"\tDECLARE_TR_FN_RET_VAR(trfnret, %s);\n"
			"\treturn trfnret;\n}\n"
			, !(pcmd->pmi->modFlags & mfActionsReturnStates) ? "\t(void) e;\n" : ""
			, core_logging_only ? "NON_CORE_DEBUG_PRINTF" : "DBG_PRINTF"
			, name
		   );
}

static void print_user_transition_function_body(FILE *fout, pMACHINE_INFO pmi)
{
	FSMLANG_DEVELOP_PRINTF(fout, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	fprintf(fout
			, "%s\t%s(\"weak: %%s\", __func__);\n"
			"\treturn pfsm->state;\n}\n\n"
			, !(pmi->modFlags & mfActionsReturnStates) ? "\t(void) e;\n" : ""
			, core_logging_only ? "NON_CORE_DEBUG_PRINTF" : "DBG_PRINTF"
		   );
}

static bool define_transition_function_from_action_array(pLIST_ELEMENT pelem, void *data)
{
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER)data;

	unsigned event_ordinal         = pich->pOtherElem->ordinal;
	unsigned state_ordinal         = pelem->ordinal;

	pACTION_INFO pai               = pich->ih.pmi->actionArray[event_ordinal][state_ordinal];

	if (pai)
	{
		if (
			(!strlen(pai->action->name))
			&& (pai->transition->type == STATE)
		   )
		{
			print_transition_function_signature(pich->pcmd->cFile
												, pich->pcmd
												, "transitionTo"
												, pai->transition->name
												, true
											   );
			print_transition_function_body(pich->pcmd->cFile
										   , pich->pcmd
										   , pai->transition->name
										  );
		}
	}

	return false;
}

static bool define_action_array_transition_functions(pLIST_ELEMENT pelem, void *data)
{
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER)data;

	pich->pOtherElem = pelem;

	iterate_list(pich->ih.pmi->state_list
				 , define_transition_function_from_action_array
				 , pich
				);

	return false;
}

static bool define_transition_list_functions(pLIST_ELEMENT pelem, void *data)
{
	pITERATOR_CALLBACK_HELPER pich        = (pITERATOR_CALLBACK_HELPER)data;
	pID_INFO          ptransition = (pID_INFO)pelem->mbr;

	FSMLANG_DEVELOP_PRINTF(pich->pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	if (ptransition->type == STATE)
	{
		print_transition_function_signature(pich->pcmd->cFile
											, pich->pcmd
											, "transitionTo"
											, ptransition->name
											, true
										   );
		print_transition_function_body(pich->pcmd->cFile
									   , pich->pcmd
									   , ptransition->name
									  );
	}

	return false;
}

void writeStateTransitions(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	ITERATOR_CALLBACK_HELPER ich = {
		.ih = {
			.pmi = pmi
		}, .pcmd = pcmd
	};

	if (pmi->modFlags & mfActionsReturnStates)
	{
		/* grab state transitions from action array */
		iterate_list(pmi->event_list
					 , define_action_array_transition_functions
					 , &ich
					);

	}
	else
	{
		iterate_list(pmi->transition_list
					 , define_transition_list_functions
					 , &ich
					);
	}
}

static bool print_quoted_pid_name_with_ancestry_as_list_element(pLIST_ELEMENT pelem, void *data)
{
	pID_INFO         pid = (pID_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER)data;

	fprintf(pich->ih.fout
			, "%s\"%s_%s\"\n"
			, pich->ih.first ? (pich->ih.first = false, "\t ") : "\t,"
			, ufMachineName(pich->pcmd)
			, pid->name
		   );

	return false;
}

static bool print_quoted_pid_name_as_list_element(pLIST_ELEMENT pelem, void *data)
{
	pID_INFO         pid = (pID_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER)data;

	fprintf(pich->ih.fout
			, "%s\"%s\"\n"
			, pich->ih.first ? (pich->ih.first = false, "\t ") : "\t,"
			, pid->name
		   );

	return false;
}

/**
 * @brief Writes machine debug info in a short way - without name prefix
 * 
 * @param pcmd 
 * @param pmi 
 * @param cp 
 */
void writeDebugInfoShort(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	ITERATOR_CALLBACK_HELPER ich = { 0 };

	fprintf(pcmd->cFile
			, "\n#ifdef %s_DEBUG\nchar *%s_EVENT_NAMES[] = {\n"
			, ucMachineName(pcmd)
			, ucMachineName(pcmd)
		   );

	ich.ih.fout  = pcmd->cFile;
	ich.ih.first = true;
	iterate_list(pmi->event_list, print_quoted_pid_name_as_list_element, &ich);

	if (!(pmi->modFlags & mfActionsReturnStates) && !(pmi->modFlags & mfActionsReturnVoid))
	{
		fprintf(pcmd->cFile, "\t, \"noEvent\"\n");
	}

	fprintf(pcmd->cFile, "\t, \"numEvents\"\n");

	if (pmi->machine_list)
	{
		iterate_list(pmi->machine_list, print_sub_machine_event_names, &ich);
	}

	fprintf(pcmd->cFile, "};\n\n");

	fprintf(pcmd->cFile
			, "char *%s_STATE_NAMES[] = {\n"
			, ucMachineName(pcmd)
		   );

	ich.ih.first = true;
	ich.ih.pmi   = pmi;   //this got changed in the earlier list iterations
	iterate_list(pmi->state_list, print_quoted_pid_name_as_list_element, &ich);

	if (pmi->modFlags & mfActionsReturnStates)
	{
		fprintf(pcmd->cFile, "\t,\"noTransition\"\n");
	}

	fprintf(pcmd->cFile, "};\n\n");

	fprintf(pcmd->cFile, "#endif\n");
}

/**
 * @brief Writes machine debug information with machine name prefix
 * 
 * @param pcmd 
 * @param pmi 
 * @param cp 
 */
void writeDebugInfoLong(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	ITERATOR_CALLBACK_HELPER ich = { 0 };

	fprintf(pcmd->cFile
			, "\n#ifdef %s_DEBUG\nchar *%s_EVENT_NAMES[] = {\n"
			, ucfqMachineName(pcmd)
			, ucMachineName(pcmd)
		   );

	ich.ih.pmi   = pmi;
	ich.ih.fout  = pcmd->cFile;
	ich.ih.first = true;
	ich.pcmd     = pcmd;

	iterate_list(pmi->event_list
				 , print_quoted_pid_name_with_ancestry_as_list_element
				 , &ich
				);

	if (!(pmi->modFlags & mfActionsReturnStates) && !(pmi->modFlags & mfActionsReturnVoid))
	{
		fprintf(pcmd->cFile
				, "\t, \"%s_noEvent\"\n"
				, pmi->name->name
			   );
	}

	fprintf(pcmd->cFile
			, "\t, \"%s_numEvents\"\n"
			, pmi->name->name
		   );

	if (pmi->machine_list)
	{
		ich.ih.first   = false;
		iterate_list(pmi->machine_list
					 , print_sub_machine_event_names
					 , &ich
					);
	}

	fprintf(pcmd->cFile, "};\n\n");

	fprintf(pcmd->cFile
			, "char *%s_STATE_NAMES[] = {\n"
			, ucMachineName(pcmd)
		   );

	ich.ih.first = true;
	ich.ih.pmi   = pmi;   //this got changed in the earlier list iterations

	iterate_list(pmi->state_list
				 , print_quoted_pid_name_with_ancestry_as_list_element
				 , &ich
				);

	if (pmi->modFlags & mfActionsReturnStates)
	{
		fprintf(pcmd->cFile
				, "\t, \"%s_noTransition\"\n"
				, fqMachineName(pcmd)
			   );
	}

	fprintf(pcmd->cFile, "};\n\n");

	fprintf(pcmd->cFile, "#endif\n");
}

void writeDebugInfo(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	short_dbg_names ? writeDebugInfoShort(pcmd, pmi) : writeDebugInfoLong(pcmd, pmi);
}


/**
  newpCMachineData

  Allocates a new CMachineData struct.
  Sets cName to baseFileName + ".c"
  Sets hName to baseFileName + ".h"
  Sets cFile to openFile(cName,"w")
  Sets hFile to openFile(hName,"w")

  If baseFileName is NULL, cFile = hFile = stdout; and,
	cName = hName = NULL.

  Returns :

	pCMachineData on success,
	NULL						on failure.

*/
pCMachineData	newCMachineData(char *baseFileName)
{

	pCMachineData	pcmd;

	if ((pcmd = calloc(1, sizeof(CMachineData))) != NULL)
	{

		if (!baseFileName)
		{

			pcmd->pubHFile = pcmd->subMachineHFile = stdout;
			pcmd->cFile    = pcmd->hFile           = stdout;

		}
		else
		{

			/* 
			Create all file names now, even ones we may not use,
			because we want to put initialization pieces before other
			material.
			*/
			pcmd->cName               = createFileName(baseFileName, ".c");
			pcmd->pubHName            = createFileName(baseFileName, ".h");
			pcmd->hName               = createFileName(baseFileName, "_priv.h");
			pcmd->subMachineHName     = createFileName(baseFileName, "_submach.h");
			pcmd->eventsHName         = createFileName(baseFileName, "_events.h");
			pcmd->eventDataHName      = createFileName(baseFileName, "_event_data.h");
			if (!generate_instance)
			{
				pcmd->instanceMacrosHName = createFileName(baseFileName, "_instance_macros.h");
			}

			if (weak_fn_separate_file)
			{
				pcmd->weakFunctionsCName = createFileName(baseFileName, "_weak_fns.c");
			}

		}

	}

	return pcmd;

}

void destroyCMachineData(pCMachineData pcmd, int good)
{

	if (!pcmd) return;

	destroy_data_types_array(pcmd);

	if (good)
	{
		/* close the #ifndef on the header file(s) */
		fprintf(pcmd->hFile, "\n#endif\n");
		fprintf(pcmd->subMachineHFile, "\n#endif\n");
		fprintf(pcmd->eventsHFile, "\n#endif\n");

		if (pcmd->instanceMacrosHFile)
		{
			fprintf(pcmd->instanceMacrosHFile, "\n#endif\n");
		}

		if (pcmd->pubHFile && (pcmd->pubHFile != pcmd->hFile))
		{
			fprintf(pcmd->pubHFile, "\n#endif\n");
		}

		if (pcmd->eventDataHFile && (pcmd->eventDataHFile != pcmd->pubHFile))
		{
			fprintf(pcmd->eventDataHFile, "\n#endif\n");
		}

		if (!pcmd->a_sub_machine_was_encountered)
		{
			FCLOSE_AND_CLEAR(pcmd->subMachineHFile);
			(void)unlink(pcmd->subMachineHName);
			pcmd->subMachineHName = NULL;

			FCLOSE_AND_CLEAR(pcmd->instanceMacrosHFile);
			(void)unlink(pcmd->instanceMacrosHName);
			pcmd->instanceMacrosHName = NULL;

		}

		if (pcmd->parent_pcmd)
		{
			//sub-machines do not have event headers
			FCLOSE_AND_CLEAR(pcmd->eventsHFile);
			(void)unlink(pcmd->eventsHName);
		}

	}

	/* A special case, or two */
	if (pcmd->eventDataHFile == pcmd->pubHFile)
	{
		pcmd->eventDataHFile = NULL;
	}
	if (pcmd->pubHFile == pcmd->hFile)
	{
		pcmd->pubHFile = NULL;
	}

	for (CREATED_FILES cf = cf_first; cf < cf_numCreatedFiles; cf++)
	{
		if (pcmd->file_array[cf])
		{
			FCLOSE_AND_CLEAR(pcmd->file_array[cf]);
		}
	}

	/* Delete the files if something went wrong somewhere. */
	if (!good)
	{
		for (CREATED_FILES cf = cf_first; cf < cf_numCreatedFiles; cf++)
		{
			if (pcmd->file_name_array[cf])
			{
				(void)unlink(pcmd->file_name_array[cf]);
			}
		}
	}

	/* Free the file names */
	for (CREATED_FILES cf = cf_first; cf < cf_numCreatedFiles; cf++)
	{
		CHECK_AND_FREE(pcmd->file_name_array[cf]);
	}

	free(pcmd);

}

bool assignExternalEventValues(pMACHINE_INFO pmi)
{
	return !((pmi->event_list->count != pmi->external_event_designation_count)
			 || compact_action_array
			);

}

static void print_state_enum_member(char *name, pITERATOR_CALLBACK_HELPER pich)
{
	FSMLANG_DEVELOP_PRINTF(pich->ih.fout, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	char                      *machine_name = NULL;

	fprintf(pich->ih.fout
			, "\t%s%s\n"
			, pich->ih.first ? (pich->ih.first = false, "") : ", "
			, stateEnumMemberPmi(name, pich->ih.pmi, &machine_name)
		   );

	CHECK_AND_FREE(machine_name);

}

static bool write_state_enum_member(pLIST_ELEMENT pelem, void *data)
{
	pID_INFO                  pstate = (pID_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich   = (pITERATOR_CALLBACK_HELPER)data;

	if (add_doxygen_blocks && pstate->docCmnt)
	{
		print_doc_cmnt_as_doxygen_block(pich->ih.fout, pstate->docCmnt, true);
	}
	print_state_enum_member(pstate->name, pich);

	return false;
}

static bool print_event_enum_member(pLIST_ELEMENT pelem, void *data)
{
	pID_INFO pevent       = (pID_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER)data;

	if (add_doxygen_blocks && pevent->docCmnt)
	{
		print_doc_cmnt_as_doxygen_block(pich->ih.fout
										, pevent->docCmnt
										, true
									   );
	}
	fprintf(pich->ih.fout
			, pich->ih.first ? (pich->ih.first = false, "\t %s") : "\t, %s"
			, pich->ih.pmi->name->name
		   );
	fprintf(pich->ih.fout
			, assignExternalEventValues(pich->ih.pmi)
			? "_%s = %s\n"
			: "_%s%s\n"
			, pevent->name
			, assignExternalEventValues(pich->ih.pmi)
			? pevent->type_data.event_data.externalDesignation->name
			: ""
		   );
	if (pelem->ordinal == 0)
	{
		fprintf(pich->ih.fout
				, "\t, %s_firstEvent = %s_%s\n"
				, pich->ih.pmi->name->name
				, pich->ih.pmi->name->name
				, pevent->name
			   );
	}
	return false;
}

static bool print_event_cross_reference(pLIST_ELEMENT pelem, void *data)
{
	pID_INFO event       = (pID_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER)data;

	print_event_cross_reference_entry(event->name, pich);

	return false;
}

static bool print_sub_machine_event_cross_reference(pLIST_ELEMENT pelem, void *data)
{
	pMACHINE_INFO             pmi  = (pMACHINE_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER)data;

	pich->ih.pmi = pmi;
	iterate_list(pmi->event_list, print_event_cross_reference, pich);

	if (!(pmi->modFlags & ACTIONS_RETURN_FLAGS))
	{
		print_event_cross_reference_entry("noEvent", pich);
	}

	if (pmi->machine_list)
	{
		iterate_list(pmi->machine_list, print_sub_machine_event_cross_reference, pich);
		pich->ih.pmi = pmi;
	}

	return false;
}

static void print_event_cross_reference_entry(char *event_name, pITERATOR_CALLBACK_HELPER pich)
{
	/* use the counter0 field to count the events */
	fprintf(pich->ih.fout
			, eventXRefFormat0Str
			, (*pich->ih.counter0)++
		   );
	printAncestry(pich->ih.pmi, pich->ih.fout, "_", alc_lower, ai_include_self);
	fprintf(pich->ih.fout
			, eventXRefFormat1Str
			, event_name
		   );
}

static bool declare_event_user_data_union_mbrs(pLIST_ELEMENT pelem, void *data)
{
	pID_INFO         pevent = (pID_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich    = (pITERATOR_CALLBACK_HELPER)data;

	if (pevent->type_data.event_data.puser_event_data)
	{
		if (pevent->type_data.event_data.puser_event_data->data_fields)
		{
			print_tab_levels(pich->ih.fout, pich->ih.tab_level);
			fprintf(pich->ih.fout
					, "%s %s_data;\n"
					, event_data_type(pevent, pich->pcmd)
					, pevent->name
				   );
		}
	}

	return false;
}

static bool declare_event_user_data_structs(pLIST_ELEMENT pelem, void *data)
{
	pID_INFO                  pevent  = (pID_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich    = (pITERATOR_CALLBACK_HELPER)data;

	FSMLANG_DEVELOP_PRINTF(pich->ih.fout, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	if (pevent->type_data.event_data.puser_event_data)
	{
		if (pevent->type_data.event_data.puser_event_data->data_fields)
		{
			fprintf(pich->ih.fout
					, "typedef struct _%s_%s_data_ {\n"
					, machineName(pich->pcmd)
					, pevent->name
				   );

			pich->ih.tab_level = 1;
			iterate_list(pevent->type_data.event_data.puser_event_data->data_fields
						 , print_data_field
						 , pich
						);

			fprintf(pich->ih.fout
					, "} %s, *p%s;\n\n"
					, event_data_type(pevent, pich->pcmd)
					, event_data_type(pevent, pich->pcmd)
					);
		}
	}

	return false;
}

static bool print_sub_machine_as_enum_member(pLIST_ELEMENT pelem, void *data)
{
	pMACHINE_INFO             pmi  = (pMACHINE_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER)data;
	char                      *cp  = NULL;

	fprintf(pich->ih.fout
			, "\t%s %s_e\n"
			, pich->ih.first ? "" : ", "
			, generate_instance ? machineNamePmi(pmi) : fqMachineNamePmi(pmi, &cp)
		   );
	CHECK_AND_FREE(cp);

	if (pich->ih.first)
	{
		pich->ih.first = false;

		fprintf(pich->ih.fout
				, "\t, %s_firstSubMachine = %s_e\n"
				, fqMachineName(pich->pcmd)
				, generate_instance ? machineNamePmi(pmi) : fqMachineNamePmi(pmi, &cp)
			   );
		CHECK_AND_FREE(cp);
	}

	return false;
}

static bool declare_sub_machine_if(pLIST_ELEMENT pelem, void *data)
{
	pMACHINE_INFO             pmi  = (pMACHINE_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER)data;
	char                      *cp  = NULL;

	FSMLANG_DEVELOP_PRINTF(pich->ih.fout, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	fprintf(pich->ih.fout
			, "extern %s %s_sub_fsm_if;\n"
			, subFsmIfType(pich->pcmd)
			, nfMachineNamePmi(pmi, &cp)
		   );

	if (cp)
	{
		free(cp);
	}

	return false;
}

static void declare_parent_event_reference_data_structures(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	ITERATOR_CALLBACK_HELPER ich = { 0 };

	FILE *fout = generate_instance ? pcmd->subMachineHFile : pcmd->pubHFile;

	FSMLANG_DEVELOP_PRINTF(pcmd->subMachineHFile, "/* FSMLANG DEVELOP: %s */\n", __func__);

	if (pmi->data)
	{
		fprintf(fout
				, "typedef void (*%s)(p%s,const void *);\n"
				, dataTranslationFnType(pcmd)
				, fsmDataType(pcmd)
			   );
	}

	fprintf(fout
			, "/* Some sub-machines share parent events. */\n"
		   );

	fprintf(fout
			, "typedef struct _%s_shared_event_str_ %s, *p%s;\n"
			, machineName(pcmd)
			, sharedEventStrType(pcmd)
			, sharedEventStrType(pcmd)
		   );

	fprintf(fout
			, "struct _%s_shared_event_str_\n{\n"
			, machineName(pcmd)
		   );

	fprintf(fout
			, "\t%-*sevent;\n"
			, (int)pcmd->shared_event_str_format_width
			, eventType(pcmd)
		   );

	fprintf(fout
			, "\tp%-*spsub_fsm_if;\n"
			, (int)pcmd->shared_event_str_format_width - 1
			, subFsmIfType(pcmd)
		   );

	fprintf(fout
			, "};\n"
		   );

	ich.ih.fout = fout;
	ich.ih.pmi  = pmi;
	ich.pcmd    = pcmd;
	pcmd->shared_event_str_count = 0;

	iterate_list(pmi->event_list, declare_shared_event_lists, &ich);

	if (pcmd->shared_event_str_count)
	{
		fprintf(fout
				, "extern %s %s_pass_shared_event(p%s,p%s[]);\n\n"
				, subFsmFnReturnType(pcmd)
				, machineName(pcmd)
				, fsmType(pcmd)
				, sharedEventStrType(pcmd)
			   );
	}

	fprintf(fout
			, "\n"
		   );
}

static bool define_shared_event_lists(pLIST_ELEMENT pelem, void *data)
{
	pID_INFO pevent      = (pID_INFO)pelem->mbr;
	pEVENT_DATA ped      = &pevent->type_data.event_data;
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER)data;

	FSMLANG_DEVELOP_PRINTF(pich->ih.fout
						   , "/* FSMLANG_DEVELOP: %s; event: %s */\n"
						   , __func__
						   , pevent->name
						   );

	pich->ih.pid   = pevent;
	if (ped->psharing_sub_machines
		&& iterate_list(ped->psharing_sub_machines, find_legitimate_sharer, &pich->ih)
	   )
	{
		pich->pcmd->shared_event_str_count++;
		pich->ih.first = true;

		fprintf(pich->ih.fout, "p");
		streamHungarianToUnderbarCaps(pich->ih.fout, pich->ih.pmi->name->name);
		fprintf(pich->ih.fout
				, "_SHARED_EVENT_STR sharing_%s_%s[] =\n{\n"
				, pich->ih.pmi->name->name
				, pevent->name
			   );

		iterate_list(ped->psharing_sub_machines
					 , reference_shared_event_data_blocks
					 , pich
					);

		fprintf(pich->ih.fout
				, "\t, NULL\n"
			   );

		fprintf(pich->ih.fout
				, "};\n\n"
			   );

	}

	return false;
}

static bool print_inhibited_state_case(pLIST_ELEMENT pelem, void *data)
{
	pID_INFO pid                   = (pID_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER)data;

	if (pid->type_data.state_data.state_flags & sfInibitSubMachines)
	{
		pich->counter++;
		fprintf(pich->pcmd->cFile, "\t\tcase %s_%s:\n"
				, pich->ih.pmi->name->name
				, pid->name
			   );
	}

	return false;
}

static bool reference_shared_event_data_blocks(pLIST_ELEMENT pelem, void *data)
{
	pMACHINE_INFO             pmi  = (pMACHINE_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER)data;

	FSMLANG_DEVELOP_PRINTF(pich->ih.fout, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	if (!(pmi->modFlags & mfStateImplementing))
	{
		fprintf(pich->ih.fout
				, "\t%s&"
				, pich->ih.first ? (pich->ih.first = false, "  ") : ", "
			   );

		print_shared_event_data_block_signature(pich->ih.fout, pich->pcmd, pmi, pich->ih.pid->name, false /* do not include type information */);

		fprintf(pich->ih.fout, "\n");
	}

	return false;
}

static void define_parent_event_reference_elements(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	ITERATOR_CALLBACK_HELPER ich = { 0 };

	ich.pcmd     = pcmd;
	ich.ih.pmi   = pmi;
	ich.ih.fout  = pcmd->cFile;
	ich.ih.first = true;

	/* define arrays */
	iterate_list(pmi->event_list, define_shared_event_lists, &ich);

	if (pcmd->shared_event_str_count)
	{
		/* passing function */
		fprintf(pcmd->cFile
				, "%s %s_pass_shared_event(p%s pfsm, p%s sharer_list[])\n{\n"
				, subFsmFnReturnType(pcmd)
				, machineName(pcmd)
				, fsmType(pcmd)
				, sharedEventStrType(pcmd)
			   );

		if (!(pmi->modFlags & ACTIONS_RETURN_FLAGS))
		{
			fprintf(pcmd->cFile
					, "\t%s return_event = THIS(noEvent);\n\n"
					, eventType(pcmd)
				   );
		}

		if (pmi->submachine_inhibitor_count && !inhibiting_states_share_events)
		{
			fprintf(pcmd->cFile
					, "\tif (!doNotInhibitSubMachines(pfsm->state))\n\t\treturn %s;\n\n"
					, pmi->modFlags & ACTIONS_RETURN_FLAGS ? "" : "return_event"
				   );
		}

		fprintf(pcmd->cFile, "\tfor (p");
		streamHungarianToUnderbarCaps(pcmd->cFile, pmi->name->name);
		fprintf(pcmd->cFile
				, "_SHARED_EVENT_STR *pcurrent_sharer = sharer_list;\n\t     *pcurrent_sharer%s;\n\t     pcurrent_sharer++)\n\t{\n"
				, pmi->modFlags & ACTIONS_RETURN_FLAGS ? "" : " && return_event == THIS(noEvent)"
			   );

		print_instance_selection_share(pcmd);

		/* adjust the signature of sub fsm function to accept pointer to parent's data
			 when submachines want access.
		 */
		fprintf(pcmd->cFile
				, "\t\t%s(*(*pcurrent_sharer)->psub_fsm_if->subFSM)"
				, (pmi->heterogeneous_children || (pmi->modFlags & ACTIONS_RETURN_FLAGS)) ? "" : "return_event = "
			   );

		fprintf(pcmd->cFile
				, "(pinstance%s, (*pcurrent_sharer)->event%s);\n"
				, pmi->submachines_wanting_parent_data_count
				? ", &pfsm->data"
				: ""
				, pmi->heterogeneous_children ? ", &return_event" : ""
			   );

		fprintf(pcmd->cFile
				, "\t}\n\n"
			   );

		if (!(pmi->modFlags & ACTIONS_RETURN_FLAGS))
		{
			fprintf(pcmd->cFile
					, "\treturn return_event;\n"
				   );
		}

		fprintf(pcmd->cFile
				, "}\n\n"
			   );
	}

}

bool declare_transition_fn_ars(pLIST_ELEMENT pelem, void *data)
{
	pITERATOR_CALLBACK_HELPER pich        = ((pITERATOR_CALLBACK_HELPER)data);
	pID_INFO          ptransition = ((pID_INFO)pelem->mbr);
	pCMachineData             pcmd        = pich->pcmd;

	FSMLANG_DEVELOP_PRINTF(pich->ih.fout, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	if (add_doxygen_blocks && ptransition->docCmnt)
	{
		print_doc_cmnt_as_doxygen_block(pcmd->hFile
										, ptransition->docCmnt
										, ptransition->type_data.transition_fn_data.returns_decl == NULL
									   );
		if (ptransition->type_data.transition_fn_data.returns_decl)
		{
			iterate_list(ptransition->type_data.transition_fn_data.returns_decl
						 , print_doxygen_return_statement
						 , pich
						);

			fprintf(pcmd->hFile, "\n*/\n");
		}
	}
	print_transition_fn_declaration_ars(pich->pcmd, pich->pcmd->hFile, ptransition->name);

	return false;
}

bool declare_state_only_transition_functions_ars(pLIST_ELEMENT pelem, void *data)
{
	pITERATOR_CALLBACK_HELPER pich        = ((pITERATOR_CALLBACK_HELPER)data);
	pID_INFO          ptransition = ((pID_INFO)pelem->mbr);

	FSMLANG_DEVELOP_PRINTF(pich->ih.fout, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	if (add_doxygen_blocks && ptransition->docCmnt)
	{
		print_doc_cmnt_as_doxygen_block(pich->pcmd->hFile
										, ptransition->docCmnt
										, ptransition->type_data.transition_fn_data.returns_decl == NULL
									   );
		if (ptransition->type_data.transition_fn_data.returns_decl)
		{
			iterate_list(ptransition->type_data.transition_fn_data.returns_decl
						 , print_doxygen_return_statement
						 , pich
						);

			fprintf(pich->pcmd->hFile, "\n*/\n");
		}
	}
	print_state_only_transition_fn_declaration_ars(pich->pcmd
												   , pich->pcmd->hFile
												   , ptransition->name
												  );

	return false;
}

static void print_transition_fn_declaration_are(pCMachineData pcmd, FILE *fout, char *name)
{
	FSMLANG_DEVELOP_PRINTF(fout, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	fprintf(fout
			, "TR_FN_RETURN_TYPE %s_%s(p%s%s,%s%s);\n"
			, ufMachineName(pcmd)
			, name
			, fsmType(pcmd)
			, add_doxygen_blocks ? " pfsm /**< Pointer to FSM instance.*/" : ""
			, eventType(pcmd)
			, add_doxygen_blocks ? " e /**< The event causing the transition.*/" : ""
		   );
}

static void print_state_only_transition_fn_declaration_are(pCMachineData pcmd, FILE *fout, char *name)
{
	FSMLANG_DEVELOP_PRINTF(fout, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	fprintf(fout
			, "TR_FN_RETURN_TYPE %s_transitionTo%s(p%s%s,%s%s);\n"
			, ufMachineName(pcmd)
			, name
			, fsmType(pcmd)
			, add_doxygen_blocks ? " pfsm /**< Pointer to FSM instance.*/" : ""
			, eventType(pcmd)
			, add_doxygen_blocks ? " e /**< The event causing the transition.*/" : ""
		   );
}

bool declare_transition_fn_are(pLIST_ELEMENT pelem, void *data)
{
	pITERATOR_CALLBACK_HELPER pich        = ((pITERATOR_CALLBACK_HELPER)data);
	pID_INFO          ptransition = ((pID_INFO)pelem->mbr);
	pCMachineData             pcmd        = pich->pcmd;

	if (add_doxygen_blocks && ptransition->docCmnt)
	{
		print_doc_cmnt_as_doxygen_block(pcmd->hFile
										, ptransition->docCmnt
										, ptransition->type_data.transition_fn_data.returns_decl == NULL
									   );

		if (ptransition->type_data.transition_fn_data.returns_decl)
		{
			iterate_list(ptransition->type_data.transition_fn_data.returns_decl
						 , print_doxygen_return_statement
						 , pich
						);

			fprintf(pcmd->hFile, "\n*/\n");
		}
	}
	print_transition_fn_declaration_are(pich->pcmd
										, pich->pcmd->hFile
										, ptransition->name
									   );

	return false;
}

bool declare_state_only_transition_functions_are(pLIST_ELEMENT pelem, void *data)
{
	pITERATOR_CALLBACK_HELPER pich        = ((pITERATOR_CALLBACK_HELPER)data);
	pID_INFO          ptransition = ((pID_INFO)pelem->mbr);

	print_state_only_transition_fn_declaration_are(pich->pcmd
												   , pich->pcmd->hFile
												   , ptransition->name
												  );

	return false;
}

static void print_entry_or_exit_fn_signature(pID_INFO pstate, pITERATOR_CALLBACK_HELPER pich, ENTRY_OR_EXIT which)
{
	pID_INFO fn        = which == eoe_entry
		? pstate->type_data.state_data.entry_fn
		: pstate->type_data.state_data.exit_fn
	;
	char    *no_fn_str = which == eoe_entry
		? "onEntryTo_"
		: "onExitFrom_"
	;
	FILE    *file      = pich->define       ? pich->ih.fout : pich->pcmd->hFile;
	char    *param_type, *param_name, *doxygen_block;

	FSMLANG_DEVELOP_PRINTF(file, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	/* pick param type, name and doxygen */
	if (pstate->type_data.state_data.state_flags & sfImplementedBySubMachine)
	{
		param_type = fsmType(pich->pcmd);
		param_name = (pich->ih.pmi->data && (pich->define || add_doxygen_blocks))
			? " pfsm"
			: ""
			;
		doxygen_block = add_doxygen_blocks ? " /**< Pointer to the FSM */" : "";
	}
	else
	{
		param_type = pich->ih.pmi->data ? fsmDataType(pich->pcmd) : void_str;
		param_name = (pich->ih.pmi->data && (pich->define || add_doxygen_blocks))
			? " pdata"
			: ""
			;
		doxygen_block = add_doxygen_blocks ? " /**< Pointer to FSM instance data.*/" : "";
	}

	fprintf(file
			, "void %s%s_%s%s(%s%s%s%s)%s\n"
			, pich->define                         ? "__attribute__((weak)) " : ""
			, ufMachineName(pich->pcmd)
			, fn                                   ? fn->name                 : no_fn_str
			, fn                                   ? ""                       : pstate->name
			, param_type == void_str               ? ""                       : "p"
			, param_type
			, param_name
			, doxygen_block
			, pich->define                         ? ""                       : ";"
		   );
}

bool declare_state_entry_and_exit_functions(pLIST_ELEMENT pelem, void *data)
{
	pITERATOR_CALLBACK_HELPER pich   = ((pITERATOR_CALLBACK_HELPER)data);
	pID_INFO                  pstate = ((pID_INFO)pelem->mbr);
	pCMachineData             pcmd   = pich->pcmd;

	//we are declaring, not defining
	pich->define = false;

	if (pstate->type_data.state_data.state_flags & sfHasEntryFn)
	{
		if (add_doxygen_blocks && pstate->type_data.state_data.entry_fn->docCmnt)
		{
			print_doc_cmnt_as_doxygen_block(pcmd->hFile
											, pstate->type_data.state_data.entry_fn->docCmnt
											, true
										   );
		}
		print_entry_or_exit_fn_signature(pstate, pich, eoe_entry);
	}

	if (pstate->type_data.state_data.state_flags & sfHasExitFn)
	{
		if (add_doxygen_blocks && pstate->type_data.state_data.exit_fn->docCmnt)
		{
			print_doc_cmnt_as_doxygen_block(pcmd->hFile
											, pstate->type_data.state_data.exit_fn->docCmnt
											, true
										   );
		}
		print_entry_or_exit_fn_signature(pstate, pich, eoe_exit);
	}

	return false;
}

static void print_entry_or_exit_fn_body(pITERATOR_CALLBACK_HELPER pich)
{

	FSMLANG_DEVELOP_PRINTF(pich->pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	fprintf(pich->ih.fout
			, "{\n%s\tDBG_PRINTF(\"weak: %%s\", __func__);\n}\n\n"
			, pich->ih.pmi->data
			? "\t(void) pdata;\n\n"
			: ""
		   );
}

bool define_state_entry_and_exit_functions(pLIST_ELEMENT pelem, void *data)
{
	pITERATOR_CALLBACK_HELPER pich = ((pITERATOR_CALLBACK_HELPER)data);
	pID_INFO pstate                = ((pID_INFO)pelem->mbr);

	//we are defining
	pich->define = true;

	if (pstate->type_data.state_data.state_flags & sfHasEntryFn)
	{
		print_entry_or_exit_fn_signature(pstate, pich, eoe_entry);
		print_entry_or_exit_fn_body(pich);

	}

	if (pstate->type_data.state_data.state_flags & sfHasExitFn)
	{
		print_entry_or_exit_fn_signature(pstate, pich, eoe_exit);
		print_entry_or_exit_fn_body(pich);
	}

	return false;
}

static void print_data_translator_fn_signature(FILE *fout, pCMachineData pcmd, pID_INFO pevent, DECLARE_OR_DEFINE dod, bool *implemented_by_sub_machine)
{
	pID_INFO ptranslator = pevent->type_data.event_data.puser_event_data
							? pevent->type_data.event_data.puser_event_data->translator
							: NULL
							;
	bool machine_implemented;

	/* Set up the parameter strings. */
	char *param_type, *param_name, *doxygen_block;
	if ((pcmd->pmi->translators_implemented_by_machine != 0)
		&& (ptranslator && (ptranslator->type_data.translator_data.flags & tf_implemented_by_sub_machine))
		)
	{
		param_type = fsmType(pcmd);
		param_name = ((dod == dod_define) || add_doxygen_blocks) ? " pfsm" : empty_str;
		doxygen_block = add_doxygen_blocks ? " /**< Pointer to the FSM */" : empty_str;
		machine_implemented = true;
	}
	else
	{
		param_type = fsmDataType(pcmd);
		param_name = " pfsm_data";
		doxygen_block = add_doxygen_blocks ? " /**< Pointer to FSM instance data.*/" : empty_str;
		machine_implemented = false;
	}

	FSMLANG_DEVELOP_PRINTF(fout, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	if (pevent->type_data.event_data.puser_event_data)
	{
		fprintf(fout
				, "%s%s%s_"
				, translatorReturnType(pcmd)
				, dod == dod_declare ? " " : " __attribute__((weak)) "
				, ufMachineName(pcmd)
			   );

		if (pevent->type_data.event_data.puser_event_data->translator)
		{
			fprintf(fout
					, "%s"
					, pevent->type_data.event_data.puser_event_data->translator->name
				   );
		}
		else
		{
			fprintf(fout
					, "translate_%s_data"
					, pevent->name
				   );
		}
		fprintf(fout
				, "(p%s%s%s, %s%s%s%s)%s\n"
				, param_type
				, param_name
				, doxygen_block
				, machine_implemented ? "" : "p"
				, machine_implemented
				  ? fsmFnEventType(pcmd)
				  : event_data_type(pevent, pcmd)
				, ((dod == dod_define) || add_doxygen_blocks) ? " pdata" : ""
				, add_doxygen_blocks ? " /**< Pointer to the event's data*/" : ""
				, dod == dod_define ? "\n{" : ";"
			   );
	}

	if (implemented_by_sub_machine)
	{
		*implemented_by_sub_machine = machine_implemented;
	}

}

/**
 * The data translator functions declared here are used by
 * a top-level machine which has data-bearing events.
 * 
 * @author sstan (12/10/2023)
 * 
 * @param pelem  the mbr field must point to an ID_INFO struct,
 *  			 which itself must represent an event
 * @param data   this must point to an ITERATOR_CALLBACK_HELPER
 *  			 struct
 * 
 * @return bool  always "false"
 */
bool declare_data_translator_functions(pLIST_ELEMENT pelem, void *data)
{
	pITERATOR_CALLBACK_HELPER pich   = ((pITERATOR_CALLBACK_HELPER)data);
	pID_INFO                  pevent = ((pID_INFO)pelem->mbr);
	pCMachineData             pcmd   = pich->pcmd;
	pEVENT_DATA               ped    = &pevent->type_data.event_data;

	FSMLANG_DEVELOP_PRINTF(pich->pcmd->hFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	if ((ped->puser_event_data
		&& (ped->puser_event_data->translator && !(ped->puser_event_data->translator->type_data.translator_data.flags & tf_exclusively_implemented_by_sub_machine)))
		|| (ped->puser_event_data && !ped->puser_event_data->translator)
		)
	{
		if (add_doxygen_blocks && pevent->type_data.event_data.puser_event_data->translator->docCmnt)
		{
			print_doc_cmnt_as_doxygen_block(pcmd->hFile
											, pevent->type_data.event_data.puser_event_data->translator->docCmnt
											, true
										   );
		}
		print_data_translator_fn_signature(pich->pcmd->hFile, pich->pcmd, pevent, dod_declare, NULL);
	}

	return false;
}

static void print_sub_machine_data_translator_fn_signature(FILE *file, pCMachineData pcmd, pID_INFO pevent, DECLARE_OR_DEFINE dod)
{
	pEVENT_DATA ped         = &pevent->type_data.event_data;
	pID_INFO    ptranslator = ped->puser_event_data ? ped->puser_event_data->translator : NULL;

	FSMLANG_DEVELOP_PRINTF(file, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	if (ptranslator)
	{
		/* Set up the parameter strings. */
		char *param_type, *param_name, *doxygen_block;
		char *param_type1 = empty_str;
		char *param_name1 = empty_str;
		if (ptranslator->type_data.translator_data.flags & tf_implemented_by_sub_machine)
		{
			param_type = fsmType(pcmd);
			param_name = ((dod == dod_define) || add_doxygen_blocks) ? " pfsm" : empty_str;
			doxygen_block = add_doxygen_blocks ? " /**< Pointer to the FSM */" : empty_str;
		}
		else
		{
			param_type = fsmDataType(pcmd);
			param_name = " pfsm_data";
			doxygen_block = add_doxygen_blocks ? " /**< Pointer to FSM instance data.*/" : empty_str;
		}

		if (FDPC(file, (pcmd->pmi->modFlags & mfTranslatorImplementing))
			&& FDPC(file, (ped->parent_event->type_data.event_data.puser_event_data))
			&& FDPC(file, (ped->parent_event->type_data.event_data.puser_event_data->translator))
			&& FDPC(file, (ped->parent_event->type_data.event_data.puser_event_data->translator->type_data.translator_data.implementingMachine))
			&& FDPC(file
					, (ped->parent_event->type_data.event_data.puser_event_data->translator->type_data.translator_data.implementingMachine->type_data.machine_pid_data.pmi
					   == pcmd->pmi))
			)
		{
			if (dod == dod_define)
			{
				 param_name1 = " pevent_data";
			}
			param_type1 = machine_event_data_type(pcmd->parent_pcmd);
		}

		fprintf(file
				, "%s%s%s_%s("
				, designedTranslatorReturnType(pcmd)
				, dod == dod_define ? " __attribute__((weak)) " : " "
				, ufMachineName(pcmd)
				, ptranslator->name
			   );

		if (pcmd->pmi->data)
		{
			fprintf(file
					, "p%s%s%s, "
					, param_type
					, param_name
					, doxygen_block
				   );
		}

		fprintf(file
				, "p%s%s%s%s%s%s)%s\n"
				, fsmDataType(pcmd->parent_pcmd)
				, ((dod == dod_define) || add_doxygen_blocks) ? " pparent_data" : ""
				, add_doxygen_blocks ? " /**< Pointer to parent FSM's data.*/" : ""
				, param_type1 == empty_str ? ""	: ", p"
				, param_type1
				, param_name1
				, dod == dod_define ? "\n{" : ";"
			   );

	}
}

bool sub_machine_declare_data_translator_functions(pLIST_ELEMENT pelem, void *data)
{
	pITERATOR_CALLBACK_HELPER pich   = ((pITERATOR_CALLBACK_HELPER)data);
	pID_INFO                  pevent = ((pID_INFO)pelem->mbr);
	pCMachineData             pcmd   = pich->pcmd;

	FSMLANG_DEVELOP_PRINTF(pich->pcmd->hFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	if (add_doxygen_blocks && pevent->type_data.event_data.puser_event_data->translator->docCmnt)
	{
		print_doc_cmnt_as_doxygen_block(pcmd->hFile
										, pevent->type_data.event_data.puser_event_data->translator->docCmnt
										, true
									   );
	}
	print_sub_machine_data_translator_fn_signature(pich->pcmd->hFile
												   , pich->pcmd
												   , pevent
												   , dod_declare
												  );

	return false;
}

bool define_weak_data_translator_functions(pLIST_ELEMENT pelem, void *data)
{
	pITERATOR_CALLBACK_HELPER pich      = ((pITERATOR_CALLBACK_HELPER)data);
	pID_INFO pevent                     = ((pID_INFO)pelem->mbr);
	bool     implemented_by_sub_machine = false;

	FSMLANG_DEVELOP_PRINTF(pich->ih.fout, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	if ((pevent->type_data.event_data.puser_event_data && !pevent->type_data.event_data.puser_event_data->translator)
		|| (pevent->type_data.event_data.puser_event_data
			&& !(pevent->type_data.event_data.puser_event_data->translator->type_data.translator_data.flags & tf_exclusively_implemented_by_sub_machine))
		)
	{
		print_data_translator_fn_signature(pich->ih.fout
										   , pich->pcmd
										   , pevent
										   , dod_define
										   , &implemented_by_sub_machine
										   );

		fprintf(pich->ih.fout
				, "\t(void) %s;\n\t(void) pdata;\n\n\t%s(\"weak: %%s\", __func__);%s\n}\n\n"
				, implemented_by_sub_machine ? "pfsm" : "pfsm_data"
				, core_logging_only
				? "NON_CORE_DEBUG_PRINTF"
				: "DBG_PRINTF"
				, pich->ih.pmi->modFlags & mfTranslatorsReturnEvents
				? (pich->ih.pmi->modFlags & ACTIONS_RETURN_FLAGS
				   ? "\n\treturn THIS(numEvents);"
				   : "\n\treturn THIS(noEvent);"
				  )
				: ""
			   );
	}

	return false;
}

bool sub_machine_define_weak_data_translator_functions(pLIST_ELEMENT pelem, void *data)
{
	pITERATOR_CALLBACK_HELPER pich = ((pITERATOR_CALLBACK_HELPER)data);
	pID_INFO pevent                = ((pID_INFO)pelem->mbr);

	FSMLANG_DEVELOP_PRINTF(pich->ih.fout, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	if (pevent->type_data.event_data.puser_event_data)
	{
		print_sub_machine_data_translator_fn_signature(pich->ih.fout, pich->pcmd, pevent, dod_define);

		fprintf(pich->ih.fout
				, "%s\t(void) pparent_data;\n\n\t%s(\"weak: %%s\", __func__);%s\n}\n\n"
				, pich->ih.pmi->data ? "\t(void) pfsm_data;\n" : ""
				, core_logging_only ? "NON_CORE_DEBUG_PRINTF" : "DBG_PRINTF"
				, pich->ih.pmi->modFlags & mfTranslatorsReturnEvents
				? (pich->ih.pmi->modFlags & ACTIONS_RETURN_FLAGS
				   ? "\n\treturn THIS(numEvents);"
				   : "\n\treturn THIS(noEvent);"
				  )
				: ""
			   );
	}

	return false;
}

static void print_native_prologue(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	FILE *f_array[] = {
		pcmd->hFile
		, pcmd->subMachineHFile
		, pcmd->pubHFile
		, pcmd->eventsHFile
		, pcmd->eventDataHFile == pcmd->pubHFile ? NULL : pcmd->eventDataHFile
	};

	for (unsigned long f_iterator = 0; f_iterator < sizeof(f_array) / sizeof(f_array[0]); f_iterator++)
	{
		if (f_array[f_iterator] == NULL)
		{
			continue;
		}
		fprintf(f_array[f_iterator]
				, "#ifndef %s_NATIVE_PROLOG\n#define %s_NATIVE_PROLOG\n%s\n#endif\n\n"
				, fsmType(pcmd)
				, fsmType(pcmd)
				, pmi->native_prologue
			   );
	}
}

void print_native_epilogue(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	FILE *f_array[] = {
		pcmd->hFile
		, pcmd->subMachineHFile
		, pcmd->pubHFile
		, pcmd->eventsHFile
		, pcmd->eventDataHFile == pcmd->pubHFile ? NULL : pcmd->eventDataHFile
	};

	for (unsigned long f_iterator = 0; f_iterator < sizeof(f_array) / sizeof(f_array[0]); f_iterator++)
	{
		if (f_array[f_iterator] == NULL)
		{
			continue;
		}
		fprintf(f_array[f_iterator]
				, "#ifndef %s_NATIVE_EPILOG\n#define %s_NATIVE_EPILOG\n%s\n#endif\n\n"
				, fsmType(pcmd)
				, fsmType(pcmd)
				, pmi->native_epilogue
			   );
	}
}

void subMachineHeaderStart(pFSMCOutputGenerator pfsmcog
						   , bool add_num_states
						  )
{
	pCMachineData pcmd = pfsmcog->pcmd;
	pMACHINE_INFO pmi  = pfsmcog->pcmd->pmi;

	ITERATOR_CALLBACK_HELPER ich = { 0 };
	char *cp = NULL;

	FSMLANG_DEVELOP_PRINTF(pcmd->hFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);
	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	ich.ih.fout      = pcmd->hFile;
	ich.ih.pmi       = pmi;

	/* put the native code segment out to relevant headers */
	if (pmi->native_prologue) print_native_prologue(pcmd, pmi);

	fprintf(pcmd->hFile
			, "#ifdef %s_DEBUG\n"
			, ucfqMachineName(pcmd)
		   );
	fprintf(pcmd->hFile, "#include <stdio.h>\n");
	fprintf(pcmd->hFile, "#include <stdlib.h>\n");
	fprintf(pcmd->hFile, "#endif\n\n");

	if (pmi->has_single_pai_events || (pmi->submachine_inhibitor_count > 0))
	{
		fprintf(pcmd->hFile, "#include <stdbool.h>\n");
	}

	if (core_logging_only)
	{
		fprintf(pcmd->hFile, "#ifndef NON_CORE_DEBUG_PRINTF\n#define NON_CORE_DEBUG_PRINTF(...) \n#endif\n\n");
	}

	fprintf(pcmd->hFile
			, "/*\n\tsub-machine events are included in the top-level machine event enumeration.\n"
		   );

	fprintf(pcmd->hFile
			, "\tThese macros set the appropriate names for events from THIS machine\n"
		   );

	fprintf(pcmd->hFile
			, "\tand those from the PARENT machine.\n"
		   );

	fprintf(pcmd->hFile
			, "\n\tThey may be turned off as needed.\n*/\n"
		   );

	fprintf(pcmd->hFile
			, "#ifndef NO_CONVENIENCE_MACROS\n"
		   );

	pfsmcog->wconvenience_macros(pfsmcog);

	define_ancestor_macros(pcmd->hFile, pcmd);

	if (pmi->parent && pmi->parent->data)
	{
		fprintf(pcmd->hFile
				, "#undef PARENT_DATA_TYPE_PTR\n#define PARENT_DATA_TYPE_PTR p%s\n"
				, fsmDataType(pcmd->parent_pcmd)
			   );
	}

	CHECK_AND_FREE(cp);

	// This closes the NO_CONVENIENCE_MACROS block
	fprintf(pcmd->hFile
			, "#endif\n"
		   );

	fprintf(pcmd->hFile
			, "\n#ifdef %s_DEBUG\n"
			, short_dbg_names ? ucMachineName(pcmd) : ucfqMachineName(pcmd)
		   );
	fprintf(pcmd->hFile
			, "extern char *%s_EVENT_NAMES[];\n"
			, ucMachineName(pcmd)
		   );
	fprintf(pcmd->hFile
			, "extern char *%s_STATE_NAMES[];\n"
			, ucMachineName(pcmd)
		   );
	fprintf(pcmd->hFile, "#endif\n\n");

	/* put the state enum into the header file */
	FILE *fout_state_enum = generate_instance
		? pcmd->hFile
		: (pcmd->parent_pcmd ? pcmd->parent_pcmd->instanceMacrosHFile : pcmd->instanceMacrosHFile)
	;
	fprintf(fout_state_enum
			, "typedef enum {\n"
		   );


	ich.ih.first = true;
	ich.ih.fout  = fout_state_enum;
	iterate_list(pmi->state_list, write_state_enum_member, &ich);

	/*
	  Though not a state, this needs have a value
		different from any state. Moreover, it could
		be said to bear the same relation to states
		as noEvent does to events.
	*/
	if (pmi->modFlags & mfActionsReturnStates)
	{
		print_state_enum_member("noTransition", &ich);
	}

	if (add_num_states)
	{
		print_state_enum_member("numStates", &ich);
	}

	fprintf(fout_state_enum
			, "}%s %s;\n\n"
			, compact_action_array ? " __attribute__((__packed__))" : " "
			, stateType(pcmd)
		   );

	ich.ih.fout = pcmd->hFile;

	/* put the data struct typedef into the header file */
	if (pmi->data)
	{
		fprintf(pmi->machine_list ? pcmd->subMachineHFile : pcmd->hFile
				, "typedef struct _%s_data_struct_ %s, *p%s;\n"
				, generate_instance ? machineName(pcmd) : fqMachineName(pcmd)
				, fsmDataType(pcmd)
				, fsmDataType(pcmd)
			   );

	}

	/* put the machine struct typedef into the header */
	fprintf(pmi->machine_list ? pcmd->subMachineHFile : pcmd->hFile
			, "typedef struct _%s_struct_ %s, *p%s;\n"
			, generate_instance ? machineName(pcmd) : fqMachineName(pcmd)
			, fsmType(pcmd)
			, fsmType(pcmd)
		   );

	if (pmi->machine_list)
	{
		/* The sub-machine header will hold things needed by the private header. */
		fprintf(pcmd->hFile
				, "#include \"%s\"\n"
				, pcmd->subMachineHName
			   );
	}

	if (generate_instance && (num_instances == 1))
	{
		fprintf(pcmd->hFile
				, "extern p%s p%s;\n\n"
				, fsmType(pcmd)
				, machineName(pcmd)
			   );
	}

	/* put the action function typedef into the header */
	fprintf(pcmd->hFile
			, "typedef %s (*%s)(p%s);\n\n"
			, actionReturnType(pcmd)
			, actionFnType(pcmd)
			, fsmType(pcmd)
		   );

	/* typedef transition functions, if we have any */
	pfsmcog->wtransition_fn_typedef(pfsmcog);

	/* typedef the FSM function */
	fprintf(pcmd->hFile
			, "typedef %s (*%s)(p%s"
			, subFsmFnReturnType(pcmd)
			, fsmFnType(pcmd)
			, fsmType(pcmd)
		   );

	if (pmi->parent->submachines_wanting_parent_data_count)
	{
		fprintf(pcmd->hFile
				, ",p%s"
				, fsmDataType(pcmd->parent_pcmd)
			   );
	}

	fprintf(pcmd->hFile
			, ",%s"
			, fsmFnEventType(pcmd)
			);

	if (pmi->modFlags & mfTranslatorImplementing)
	{
		fprintf(pcmd->hFile
				, ",p%s"
				, machine_event_data_type(pcmd->parent_pcmd)
				);
	}

	if (pmi->parent->heterogeneous_children
		&& (pmi->modFlags & ACTIONS_RETURN_FLAGS)
		)
	{
		fprintf(pcmd->hFile
				, ",p%s"
				, subFsmFnEventType(pcmd->parent_pcmd)
			   );
	}

	fprintf(pcmd->hFile
			, ");\n\n"
			);

	/* declare the FSM function */
	FILE *fout_instance = generate_instance ? pcmd->cFile : pcmd->hFile;
	fprintf(fout_instance
			, "%s %s %sFSM(p%s"
			, generate_instance ? "static" : "extern"
			, subFsmFnReturnType(pcmd)
			, generate_instance ? machineName(pcmd) : fqMachineName(pcmd)
			, fsmType(pcmd)
		   );

	if (pmi->parent->submachines_wanting_parent_data_count)
	{
		fprintf(fout_instance
				, ",p%s"
				, fsmDataType(pcmd->parent_pcmd)
			   );
	}

	fprintf(fout_instance
			, ",%s"
			, fsmFnEventType(pcmd)
			);

	if (pmi->modFlags & mfTranslatorImplementing)
	{
		fprintf(fout_instance
				, ",p%s"
				, machine_event_data_type(pcmd->parent_pcmd)
				);
	}

	if (pmi->parent->heterogeneous_children
		&& (pmi->modFlags & ACTIONS_RETURN_FLAGS)
		)
	{
		fprintf(fout_instance
				, ",p%s"
				, subFsmFnEventType(pcmd->parent_pcmd)
				);
	}

	fprintf(fout_instance
			, ");\n\n"
			);

	if (generate_instance)
	{
		fprintf(pcmd->cFile
				, "static void * const %s_INSTANCES[%s_numInstances];\n"
				, machineName(pcmd)
				, uaMachineName(pcmd)
			   );
	}

	/* put the data structure definition into the header */
	if (pmi->data)
	{

		FILE *fout;

		if (generate_instance)
		{
			fout = pmi->machine_list ? pcmd->subMachineHFile : pcmd->hFile;
		}
		else
		{
			fout = pcmd->pubHFile;
		}

		fprintf(fout
				, "struct _%s_data_struct_ {\n"
				, generate_instance ? machineName(pcmd) : fqMachineName(pcmd)
			   );

		ich.ih.tab_level = 1;
		ich.ih.fout      = fout;
		iterate_list(pmi->data, print_data_field, &ich);

		fprintf(fout
				, "};\n\n"
			   );
	}

	if (pmi->machine_list)
	{
		printSubMachinesDeclarations(pcmd, pmi);
		declare_artifact_implementing_machine_run_functions(pcmd);
	}

}

void print_transition_fn_declaration_ars(pCMachineData pcmd, FILE *fout, char *name)
{
	FSMLANG_DEVELOP_PRINTF(fout, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	fprintf(fout
			, "%s %s_%s(p%s%s);\n"
			, stateType(pcmd)
			, ufMachineName(pcmd)
			, name
			, fsmType(pcmd)
			, add_doxygen_blocks ? " pfsm /**< Pointer to FSM instance.*/" : ""
		   );
}

static void print_state_only_transition_fn_declaration_ars(pCMachineData pcmd, FILE *fout, char *name)
{
	FSMLANG_DEVELOP_PRINTF(fout, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	fprintf(fout
			, "TR_FN_RETURN_TYPE %s_transitionTo%s(p%s%s);\n"
			, ufMachineName(pcmd)
			, name
			, fsmType(pcmd)
			, add_doxygen_blocks ? " pfsm /**< Pointer to FSM instance.*/" : ""
		   );
}

/**
 * This function defines "upward looking" structures used by a
 * parent machine to share events to a sub-machine.
 * 
 * @author sstan (12/10/2023)
 * 
 * @param pelem  this must point to a mbr element of type
 *  			 pID_INFO, which itself points to an event.
 * @param data   this must point to an ITERATOR_CALLBACK_HELPER
 *  			 structure.
 * 
 * @return bool always "false"
 */
static bool define_needed_shared_event_structures(pLIST_ELEMENT pelem, void *data)
{
	pID_INFO pevent      = (pID_INFO)pelem->mbr;
	pEVENT_DATA ped      = &pevent->type_data.event_data;
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER)data;

	FSMLANG_DEVELOP_PRINTF(pich->ih.fout, "/* FSMLANG_DEVELOP: %s */\n", __func__);
	FSMLANG_DEVELOP_PRINTF(pich->ih.fout
			,"/* machine %s; event %s */\n"
			, pich->ih.pmi->name->name
			, pevent->name
			);

	if (ped->shared_with_parent
		&& !((pich->ih.pmi->modFlags & mfTranslatorImplementing)
			 && ped->parent_event->type_data.event_data.puser_event_data
			 && ped->parent_event->type_data.event_data.puser_event_data->translator
			 && (ped->parent_event->type_data.event_data.puser_event_data->translator->type_data.translator_data.implementingMachine->type_data.machine_pid_data.pmi == pich->ih.pmi)
			 )
		)
	{

		print_shared_event_data_block_signature(pich->ih.fout
												, pich->pcmd->parent_pcmd
												, pich->ih.pmi
												, pevent->name
												, true /* include type information */
											   );

		fprintf(pich->ih.fout, " = {\n");

		fprintf(pich->ih.fout
				, "\t  .event               = THIS(%s)\n"
				, pevent->name
			   );

		fprintf(pich->ih.fout
				, "\t, .psub_fsm_if         = &%s_sub_fsm_if\n"
				, nfMachineName(pich->pcmd)
			   );

		fprintf(pich->ih.fout, "};\n\n");

	}

	return false;
}

void possiblyDefineSubMachineSharedEventStructures(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	ITERATOR_CALLBACK_HELPER ich = { 0 };

	if (pmi->shared_event_count
		&& !(pmi->modFlags & mfStateImplementing)
	   )
	{
		ich.ih.pmi  = pmi;
		ich.pcmd = pcmd;
		ich.ih.fout = pcmd->cFile;

		iterate_list(pmi->event_list
					 , define_needed_shared_event_structures
					 , &ich
					 );
	}

}

static void define_sub_machine_fn_signature(smfn_e which, pCMachineData pcmd)
{
	fprintf(pcmd->cFile
			, "\n%s THIS(%ssub_machine_fn)(const void *pfsm"
			, pcmd->parent_pcmd->pmi->heterogeneous_children ? "void" : subFsmFnReturnType(pcmd)
			, which == smfn_normal ? "" : "translator_" 
		   );

	if (pcmd->pmi->parent->submachines_wanting_parent_data_count)
	{
		fprintf(pcmd->cFile
				, ", p%s pparent_data"
				, fsmDataType(pcmd->parent_pcmd)
			   );
	}

	fprintf(pcmd->cFile
			, ", %s e"
			, subFsmFnEventType(pcmd->parent_pcmd)
		   );

	if (which == smfn_translator)
	{
		fprintf(pcmd->cFile
				, ", p%s pevent_data"
				, machine_event_data_type(pcmd->parent_pcmd)
				);
	}

	if (pcmd->parent_pcmd->pmi->heterogeneous_children)
	{
		fprintf(pcmd->cFile
				, ", p%s preturn_event"
				, subFsmFnEventType(pcmd->parent_pcmd)
				);
	}
}

static void define_sub_machine_fn(smfn_e which, pCMachineData pcmd)
{
	define_sub_machine_fn_signature(which, pcmd);

	fprintf(pcmd->cFile
			, ")\n{\n"
			);

	fprintf(pcmd->cFile
			, "\t%s((FSM_TYPE_PTR)pfsm)->fsm((FSM_TYPE_PTR)pfsm%s, e%s%s);\n}\n\n"
			, pcmd->parent_pcmd->pmi->heterogeneous_children
			  ? (!(pcmd->pmi->modFlags & ACTIONS_RETURN_FLAGS)
			    ? "*preturn_event =  "
				: ""
				)
	          : (pcmd->pmi->modFlags & ACTIONS_RETURN_FLAGS
	             ? ""
	             : "return "
				 )
			, (pcmd->pmi->parent->submachines_wanting_parent_data_count)
			  ? ", pparent_data"
			  : ""
			, which == smfn_normal
			  ? (pcmd->pmi->modFlags & mfTranslatorImplementing) ? ", NULL" : ""
			  : ", pevent_data"
			, (pcmd->parent_pcmd->pmi->heterogeneous_children
			   && (pcmd->pmi->modFlags & ACTIONS_RETURN_FLAGS)
			   )
			  ? ", preturn_event"
			  : ""
		   );
}

void defineSubMachineIF(pCMachineData pcmd)
{
	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	define_sub_machine_fn(smfn_normal, pcmd);

	if (pcmd->pmi->modFlags & mfTranslatorImplementing)
	{
		define_sub_machine_fn(smfn_translator, pcmd);
	}

	fprintf(pcmd->cFile
			, "%s %s_sub_fsm_if =\n{\n"
			, subFsmIfType(pcmd->parent_pcmd)
			, nfMachineName(pcmd)
		   );

	fprintf(pcmd->cFile
			, "\t  .subFSM = THIS(sub_machine_fn)\n"
		   );

	if (pcmd->pmi->modFlags & mfTranslatorImplementing)
	{
		fprintf(pcmd->cFile
				, "\t, .translatorSubFSM = THIS(translator_sub_machine_fn)\n"
			   );
	}

	if (generate_instance)
	{
		fprintf(pcmd->cFile
				, "\t, .instanceArray = &%s_INSTANCES\n"
				, machineName(pcmd)
			   );
	}
	else
	{
		fprintf(pcmd->cFile
				, "\t, .index = %s_e\n"
				,  fqMachineName(pcmd)
			   );
	}

	fprintf(pcmd->cFile
			, "\t, .first_event = THIS(firstEvent)\n"
		   );

	fprintf(pcmd->cFile
			, "\t, .last_event = THIS(%s)\n"
			, pcmd->pmi->machine_list ? "lastEvent" : "noEvent"
		   );

	fprintf(pcmd->cFile
			, "};\n\n"
		   );

}

void defineSubMachineArray(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	ITERATOR_CALLBACK_HELPER ich = { 0 };
	static char *common_str = "%sconst p%s %s_sub_fsm_if_array[%s_numSubMachines]%s\n";

	if (pmi->machine_list)
	{
		if (!generate_instance)
		{
			fprintf(pcmd->pubHFile
					, common_str
					, "extern "
					, subFsmIfType(pcmd)
					, machineName(pcmd)
					, fqMachineName(pcmd)
					, ";\n"
				   );
		}
		fprintf(pcmd->cFile
				, common_str
				, generate_instance ? "\nstatic " : "\n"
				, subFsmIfType(pcmd)
				, machineName(pcmd)
				, fqMachineName(pcmd)
				, " =\n{"
			   );

		ich.pcmd  = pcmd;
		ich.ih.pmi   = pmi;
		ich.ih.first = true;
		iterate_list(pmi->machine_list, print_sub_machine_if, &ich);

		fprintf(pcmd->cFile
				, "};\n\n"
			   );

		if (pmi->parent_event_reference_count)
		{
			define_parent_event_reference_elements(pcmd, pmi);
		}

	}
}

void print_action_function_declaration(pCMachineData pcmd, char *name)
{
	FSMLANG_DEVELOP_PRINTF(pcmd->hFile
						   , "/* FSMLANG_DEVELOP: %s */\n"
						   , __func__
						   );

	fprintf(pcmd->hFile
			, "%s %s_%s(p%s%s);\n"
			, actionReturnType(pcmd)
			, ufMachineName(pcmd)
			, name
			, fsmType(pcmd)
			, add_doxygen_blocks ? " pfsm /**< Pointer to FSM instance.*/" : ""
		   );
}

bool declare_action_function(pLIST_ELEMENT pelem, void *data)
{
	pITERATOR_CALLBACK_HELPER pich     = ((pITERATOR_CALLBACK_HELPER)data);
	pID_INFO                  pid_info = ((pID_INFO)pelem->mbr);
	pCMachineData             pcmd     = pich->pcmd;

	FSMLANG_DEVELOP_PRINTF(pcmd->hFile
						   , "/* FSMLANG_DEVELOP: %s */\n"
						   , __func__
						   );

	if (pid_info->name && strlen(pid_info->name))
	{
		if (add_doxygen_blocks && pid_info->docCmnt)
		{
			print_doc_cmnt_as_doxygen_block(pcmd->hFile
											, pid_info->docCmnt
											, pid_info->type_data.action_data.action_returns_decl == NULL
										   );

			if (pid_info->type_data.action_data.action_returns_decl)
			{
				iterate_list(pid_info->type_data.action_data.action_returns_decl
							 , print_doxygen_return_statement
							 , pich
							);

				fprintf(pcmd->hFile, "\n*/\n");
			}
		}
		print_action_function_declaration(pich->pcmd, pid_info->name);
	}

	return false;
}

bool print_sub_machine_if(pLIST_ELEMENT pelem, void *data)
{
	pMACHINE_INFO pmi              = (pMACHINE_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER)data;
	char                      *cp  = NULL;

	FSMLANG_DEVELOP_PRINTF(pich->pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	fprintf(pich->pcmd->cFile
			, "\t%s&%s_sub_fsm_if\n"
			, pich->ih.first ? (pich->ih.first = false, "") : ", "
			, nfMachineNamePmi(pmi, &cp)
		   );

	if (cp)
	{
		free(cp);
	}

	return false;
}

void print_weak_action_function_body_omitting_return_statement(char *name, pITERATOR_HELPER pih)
{
	fprintf(pih->fout
			, "ACTION_RETURN_TYPE __attribute__((weak)) UFMN(%s)(FSM_TYPE_PTR pfsm)\n{\n"
			, name
		   );

	fprintf(pih->fout
			, "\t%s(\"weak: %%s\", __func__);\n"
			, core_logging_only ? "NON_CORE_DEBUG_PRINTF" : "DBG_PRINTF"
		   );

	fprintf(pih->fout
			, "\t(void) pfsm;\n"
		   );

}

bool define_weak_action_function(pLIST_ELEMENT pelem, void *data)
{
	pITERATOR_CALLBACK_HELPER pich = ((pITERATOR_CALLBACK_HELPER)data);
	pID_INFO pid_info              = ((pID_INFO)pelem->mbr);

	FSMLANG_DEVELOP_PRINTF(pich->pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	if (pid_info->name && strlen(pid_info->name))
	{
		print_weak_action_function_body_omitting_return_statement(pid_info->name, &pich->ih);

		/* if this action is associated with a shared event, it will have exactly one event */
		pID_INFO pevent = (pID_INFO)find_nth_list_member(pid_info->type_data.action_data.actionInfo->matrix->event_list, 0);
		pEVENT_DATA ped = &pevent->type_data.event_data;

		/* and, that event will have a list of sharing machines */
		pich->ih.pid = pevent;
		if (ped->psharing_sub_machines
			&& iterate_list(ped->psharing_sub_machines, find_legitimate_sharer, &pich->ih)
		   )
		{
			fprintf(pich->ih.fout
					, "\t%s%s_pass_shared_event(pfsm, sharing_%s_%s);\n"
					, pich->ih.pmi->modFlags & ACTIONS_RETURN_FLAGS ? "" : "return "
					, machineName(pich->pcmd)
					, machineName(pich->pcmd)
					, pevent->name
				   );

			if (pich->ih.pmi->modFlags & mfActionsReturnStates)
			{
				fprintf(pich->ih.fout
						, "\treturn STATE(noTransition);\n"
					   );
			}
		}
		else
		{
			if (!(pich->ih.pmi->modFlags & mfActionsReturnVoid))
			{
				fprintf(pich->ih.fout
						, "\treturn %s;\n"
						, pich->ih.pmi->modFlags & mfActionsReturnStates
						? "STATE(noTransition)"
						: "THIS(noEvent)"
					   );
			}

		}

		fprintf(pich->ih.fout
				, "}\n\n"
			   );

	}

	return false;
}

bool define_event_passing_actions(pLIST_ELEMENT pelem, void *data)
{
	pITERATOR_CALLBACK_HELPER pich = ((pITERATOR_CALLBACK_HELPER)data);
	pID_INFO paction               = ((pID_INFO)pelem->mbr);

	FSMLANG_DEVELOP_PRINTF(pich->pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	pich->ih.fout = pich->pcmd->cFile;

	if (paction->name && strlen(paction->name))
	{

		/* if this action is associated with a shared event, it will have exactly one event */
		pID_INFO pevent = (pID_INFO)find_nth_list_member(paction->type_data.action_data.actionInfo->matrix->event_list, 0);
		pEVENT_DATA ped = &pevent->type_data.event_data;

		pich->ih.pid = pevent;

		FSMLANG_DEVELOP_PRINTF(pich->pcmd->cFile
							   , "/* action: %s; event: %s */\n"
							   , paction->name, pevent->name
							   );
		/* and, that event will have a list of sharing machines */
		if (ped->psharing_sub_machines
			&& iterate_list(ped->psharing_sub_machines, find_legitimate_sharer, &pich->ih)
		   )
		{
			fprintf(pich->pcmd->cFile
					, "%s UFMN(%s)(p%s pfsm)\n{\n"
					, pich->pcmd->pmi->modFlags & ACTIONS_RETURN_FLAGS
					? actionReturnType(pich->pcmd)
					: subFsmFnReturnType(pich->pcmd)
					, paction->name
					, fsmType(pich->pcmd)
				   );

			fprintf(pich->pcmd->cFile
					, "\t%s(\"%s%%s\", __func__);\n"
					, core_logging_only ? "NON_CORE_DEBUG_PRINTF" : "DBG_PRINTF"
					, force_generation_of_event_passing_actions ? "" : "weak: "
				   );

			if (pich->ih.pmi->data == NULL)
			{
				fprintf(pich->pcmd->cFile
						, "\t(void) pfsm;\n"
					   );
			}

			fprintf(pich->pcmd->cFile
					, "\t%s%s_pass_shared_event(pfsm, sharing_%s_%s);\n%s}\n\n"
					, pich->pcmd->pmi->modFlags & ACTIONS_RETURN_FLAGS ? "" : "return "
					, machineName(pich->pcmd)
					, machineName(pich->pcmd)
					, pevent->name
					, pich->pcmd->pmi->modFlags & mfActionsReturnStates
					? "\treturn STATE(noTransition);\n"
					: ""
				   );
		}
		else if (ped->shared_with_parent
				 // We're now looking at the parent event
				 && (pich->ih.pid = ped->parent_event, true)
				 && (pich->ih.pmi->modFlags & mfStateImplementing)
				 && iterate_list(ped->parent_event->type_data.event_data.psharing_sub_machines, find_legitimate_sharer, &pich->ih)
				 )
		{
			fprintf(pich->pcmd->cFile
					, "%s UFMN(%s)(p%s pfsm)\n{\n"
					, pich->pcmd->pmi->modFlags & ACTIONS_RETURN_FLAGS
					? actionReturnType(pich->pcmd)
					: subFsmFnReturnType(pich->pcmd)
					, paction->name
					, fsmType(pich->pcmd)
				   );

			fprintf(pich->pcmd->cFile
					, "\t%s(\"%s%%s\", __func__);\n"
					, core_logging_only ? "NON_CORE_DEBUG_PRINTF" : "DBG_PRINTF"
					, force_generation_of_event_passing_actions ? "" : "weak: "
				   );

			fprintf(pich->pcmd->cFile
					, "\t%sshare_parent_event_%s(pfsm->%s);\n%s}\n\n"
					, pich->pcmd->pmi->modFlags & ACTIONS_RETURN_FLAGS
					  ? ""
					  : "return "
					, pevent->name
					, generate_instance ? "instance" : "parent"
					, pich->pcmd->pmi->modFlags & mfActionsReturnStates
					  ? "\treturn STATE(noTransition);\n"
					  : ""
					);

		}

	}

	return false;
}

void defineEventPassingActions(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	ITERATOR_CALLBACK_HELPER ich = { 0 };
	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	ich.pcmd      = pcmd;
	ich.ih.pmi    = pmi;

	iterate_list(pmi->action_list
				 , define_event_passing_actions
				 , &ich
				);
}

void defineWeakDataTranslatorStubs(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	ITERATOR_CALLBACK_HELPER ich = { 0 };

	ich.pcmd    = pcmd;
	ich.ih.pmi  = pmi;
	ich.ih.fout = weak_fn_separate_file
		? pcmd->weakFunctionsCFile
		: pcmd->cFile
	;

	iterate_list(pmi->event_list
				 , define_weak_data_translator_functions
				 , &ich
				);

	fprintf(pcmd->hFile, "\n");
}

void defineSubMachineWeakDataTranslatorStubs(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	ITERATOR_CALLBACK_HELPER ich = { 0 };

	ich.pcmd    = pcmd;
	ich.ih.pmi  = pmi;
	ich.ih.fout = weak_fn_separate_file
		? pcmd->weakFunctionsCFile
		: pcmd->cFile
	;

	iterate_list(pmi->event_list
				 , sub_machine_define_weak_data_translator_functions
				 , &ich
				);

	fprintf(pcmd->hFile, "\n");
}

static void defineSubMachineInhibitor(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	ITERATOR_CALLBACK_HELPER ich = { 0 };

	ich.pcmd      = pcmd;
	ich.ih.pmi       = pmi;
	ich.counter   = 0;

	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	fprintf(pcmd->cFile, "\nstatic bool doNotInhibitSubMachines(");
	streamHungarianToUnderbarCaps(pcmd->cFile, pmi->name->name);
	fprintf(pcmd->cFile, "_STATE s)\n{\n");

	fprintf(pcmd->cFile, "\tswitch (s)\n\t{\n");

	iterate_list(pmi->state_list
				 , print_inhibited_state_case
				 , &ich
				);

	fprintf(pcmd->cFile
			, "\t\t\treturn false;\n%s\n\t}\n"
			, ich.counter < pmi->state_list->count ? "\n\t\tdefault:\n\t\t\treturn true;" : ""
		   );

	fprintf(pcmd->cFile
			, "}\n\n"
		   );

	if (pmi->submachine_inhibitor_count == pmi->state_list->count)
	{
		printf("warning: (%s) all states inhibit sub machines\n"
			   , pmi->name->name
			  );
	}
}

void defineSubMachineFinder(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	if (pmi->submachine_inhibitor_count)
	{
		defineSubMachineInhibitor(pcmd, pmi);
	}

	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	fprintf(pcmd->cFile
			, "\nstatic %s findAndRunSubMachine(p%s pfsm, %s e)\n{\n"
			, subFsmFnReturnType(pcmd)
			, fsmType(pcmd)
			, eventType(pcmd)
		   );

	if (pmi->heterogeneous_children)
	{
		fprintf(pcmd->cFile
				, "\t%s return_event = THIS(noEvent);\n\n"
				, subFsmFnEventType(pcmd)
				);
	}

	fprintf(pcmd->cFile
			, "\tfor (%s machineIterator = THIS(firstSubMachine);\n"
			"\t     machineIterator < THIS(numSubMachines);\n"
			"\t     machineIterator++\n\t    )\n\t{\n"
			, subMachineEnumType(pcmd)
		   );

	fprintf(pcmd->cFile
			, "\t\t\tif (\n\t\t\t   ((*pfsm->subMachineArray)[machineIterator]->first_event <= e)\n"
		   );

	fprintf(pcmd->cFile
			, "\t\t\t   && ((*pfsm->subMachineArray)[machineIterator]->last_event > e)\n\t\t\t    )\n"
		   );

	fprintf(pcmd->cFile
			, "\t\t\t{\n"
		   );

	print_instance_selection_find(pcmd);

	fprintf(pcmd->cFile
			, "\t\t\t\t%s((*(*pfsm->subMachineArray)[machineIterator]->subFSM)(pinstance"
			, pmi->heterogeneous_children
			  ? ""
			  : pmi->modFlags & ACTIONS_RETURN_FLAGS ? "" : "return "
		   );

	if (pmi->submachines_wanting_parent_data_count)
	{
		fprintf(pcmd->cFile
				, ", &pfsm->data"
			   );
	}

	fprintf(pcmd->cFile
			, ", e%s));\n%s"
			, pmi->heterogeneous_children ? ", &return_event" : ""
			, pmi->heterogeneous_children ? "\t\t\t\tbreak;\n" : ""
		   );

	fprintf(pcmd->cFile
			, "\t\t\t}\n"
		   );

	fprintf(pcmd->cFile
			, "\t}\n\n%s\n\n}\n\n"
			, pmi->modFlags & ACTIONS_RETURN_FLAGS
			  ? ""
			: pmi->heterogeneous_children
			   ? "\treturn return_event;"
			   : "\treturn THIS(noEvent);"
		   );
}

bool print_event_macro(pLIST_ELEMENT pelem, void *data)
{
	pMACHINE_INFO    pmi = ((pMACHINE_INFO)pelem->mbr);
	pITERATOR_CALLBACK_HELPER pich = ((pITERATOR_CALLBACK_HELPER)data);
	char *ucName;
	char *lcName;

	FSMLANG_DEVELOP_PRINTF(pich->ih.fout, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	ucnuMachineNamePmi(pmi, &ucName);
	fqMachineNamePmi(pmi, &lcName);

	fprintf(pich->ih.fout
			, "#undef %s\n"
			, ucName
			);
	fprintf(pich->ih.fout
			, "#define %s(A) %s_##A\n"
			, ucName
			, lcName
			);

	CHECK_AND_FREE(ucName);
	CHECK_AND_FREE(lcName);

	if (pmi->machine_list)
	{
		iterate_list(pmi->machine_list, print_event_macro, data);
	}

	return false;

}

static void print_shared_event_data_block_signature(FILE *file, pCMachineData pcmd, pMACHINE_INFO pmi, char *event_name, bool include_type)
{
	FSMLANG_DEVELOP_PRINTF(file, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	if (include_type)
	{
		fprintf(file
				, "%s "
				, sharedEventStrType(pcmd)
			   );
	}

	fprintf(file
			, "%s_share_%s_%s_str"
			, pmi->name->name
			, machineName(pcmd)
			, event_name
		   );

}

static bool declare_shared_event_data_blocks(pLIST_ELEMENT pelem, void *data)
{
	pMACHINE_INFO pmi    = (pMACHINE_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER)data;

	if (!(pmi->modFlags & mfStateImplementing))
	{
		pich->pcmd->shared_event_str_count++;

		fprintf(pich->ih.fout, "extern ");

		print_shared_event_data_block_signature(pich->ih.fout
												, pich->pcmd
												, pmi
												, pich->ih.pid->name
												, true /* include type information */
											   );

		fprintf(pich->ih.fout, ";\n");
	}

	return false;
}

static bool declare_shared_event_lists(pLIST_ELEMENT pelem, void *data)
{
	pID_INFO                  pevent = (pID_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich    = (pITERATOR_CALLBACK_HELPER)data;
	pEVENT_DATA               ped = &pevent->type_data.event_data;

	FSMLANG_DEVELOP_PRINTF(pich->ih.fout, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	pich->ih.pid = pevent;
	if (ped->psharing_sub_machines
		&& iterate_list(ped->psharing_sub_machines, find_legitimate_sharer, &pich->ih)
	   )
	{

		iterate_list(pevent->type_data.event_data.psharing_sub_machines
					 , declare_shared_event_data_blocks
					 , pich
					);

		fprintf(pich->ih.fout
				, "extern p%s sharing_%s_%s[];\n\n"
				, sharedEventStrType(pich->pcmd)
				, machineName(pich->pcmd)
				, pevent->name
			   );

	}

	return false;
}

void addNativeImplementationPrologIfThereIsAny(pMACHINE_INFO pmi, FILE *fout)
{
	if (pmi->native_impl_prologue)
	{
		fprintf(fout
				, "/* Begin Native Implementation Prolog */\n\n"
			   );

		fprintf(fout
				, "%s\n"
				, pmi->native_impl_prologue
			   );

		fprintf(fout
				, "/* End Native Implementation Prolog */\n\n"
			   );

	}

	/* protect ourselves from not having DBG_PRINTF defined */
	fprintf(fout, "\n#ifndef DBG_PRINTF\n#define DBG_PRINTF(...)\n");

	fprintf(fout, "#endif\n\n");

}

void addNativeImplementationEpilogIfThereIsAny(pMACHINE_INFO pmi, FILE *fout)
{
	if (pmi->native_impl_epilogue)
	{
		fprintf(fout
				, "/* Begin Native Implementation Epilog */\n\n"
			   );

		fprintf(fout
				, "%s\n"
				, pmi->native_impl_epilogue
			   );

		fprintf(fout
				, "/* End Native Implementation Epilog */\n\n"
			   );

	}
}

void declareSubMachineManagers(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	fprintf(pcmd->cFile
			, "static %s findAndRunSubMachine(p%s,%s);\n"
			, subFsmFnReturnType(pcmd)
			, fsmType(pcmd)
			, eventType(pcmd)
		   );

	if (pmi->submachine_inhibitor_count)
	{
		fprintf(pcmd->cFile
				, "static bool doNotInhibitSubMachines(%s);\n"
				, stateType(pcmd)
			   );
	}

	fprintf(pcmd->cFile, "\n");
}

void declareEventDataManager(pCMachineData pcmd)
{
	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	print_event_data_manager_signature(pcmd, dod_declare);
}

static void print_event_data_manager_signature(pCMachineData pcmd, DECLARE_OR_DEFINE dod)
{
	/* Set up the parameter strings. */
	char *param_type, *param_name;
	if (pcmd->pmi->translators_implemented_by_machine != 0)
	{
		param_type = fsmType(pcmd);
		param_name = (dod == dod_define) ? " pfsm" : empty_str;
	}
	else
	{
		param_type = fsmDataType(pcmd);
		param_name = (dod == dod_define) ? " pfsm_data" : empty_str;
	}

	fprintf(pcmd->cFile
			, "%sstatic %s translateEventData(p%s%s,%s%s)%s"
			, dod == dod_define ? "\n" : ""
			, translatorReturnType(pcmd)
			, param_type
			, param_name
			, fsmFnEventType(pcmd)
			, dod == dod_define ? " pevent" : empty_str
			, dod == dod_define
			  ? "\n{\n"
			  : ";\n\n"
		   );
}

static void print_sub_machine_data_manager_signature(pCMachineData pcmd, DECLARE_OR_DEFINE dod)
{
	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	/* Set up the parameter strings. */
	char *param_type, *param_name;
	if (pcmd->pmi->translators_implemented_by_machine != 0)
	{
		param_type = fsmType(pcmd);
		param_name = (dod == dod_define) ? " pfsm" : empty_str;
	}
	else
	{
		param_type = pcmd->pmi->data ? fsmDataType(pcmd) : empty_str;
		param_name = (pcmd->pmi->data && (dod == dod_define)) ? " pfsm_data" : empty_str;
	}

	fprintf(pcmd->cFile
			, "%sstatic %s translateEventData("
			, dod == dod_define ? "\n" : ""
			, translatorReturnType(pcmd)
		   );

	fprintf(pcmd->cFile
			, "%s%s%s%s"
			, param_type == empty_str ? "" : "p"
			, param_type
			, param_name
			, param_type == empty_str ? "" : ","
		   );

	fprintf(pcmd->cFile
			, "p%s%s,%s%s%s%s%s)%s"
			, fsmDataType(pcmd->parent_pcmd)
			, dod == dod_declare ? "" : " pparent_data"
			, fsmFnEventType(pcmd)
			, dod == dod_declare ? "" : " event"
			, pcmd->pmi->modFlags & mfTranslatorImplementing
			  ? ", p"
			  : ""
			, pcmd->pmi->modFlags & mfTranslatorImplementing
			  ? machine_event_data_type(pcmd->parent_pcmd)
			  : ""
			, pcmd->pmi->modFlags & mfTranslatorImplementing
			  ? " pevent_data"
			  : ""
			, dod == dod_declare
			  ? ";\n\n"
			  : "\n{\n"
		   );
}

void declareSubMachineEventDataManager(pCMachineData pcmd)
{
	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	print_sub_machine_data_manager_signature(pcmd, dod_declare);
}

static bool write_event_data_manager_switch_case(pLIST_ELEMENT pelem, void *data)
{
	pID_INFO pevent                = (pID_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER)data;
	pEVENT_DATA ped                = &pevent->type_data.event_data;

	FSMLANG_DEVELOP_PRINTF(pich->pcmd->cFile
						   , "/* FSMLANG_DEVELOP: %s; event: %s*/\n"
						   , __func__
						   , pevent->name
						   );

	if (pevent->type_data.event_data.puser_event_data)
	{
		pich->counter++;
		fprintf(pich->pcmd->cFile
				, "\tcase %s_%s:\n"
				, pich->ih.pmi->name->name
				, pevent->name
			   );

		char *param_name;
		bool implemented_by_sub_machine = false;
		if (FDPC(pich->pcmd->cFile, pich->ih.pmi->translators_implemented_by_machine))
		{
			if (ped->puser_event_data->translator
						  && FDPC(pich->pcmd->cFile, (ped->puser_event_data->translator->type_data.translator_data.flags & TF_BY_MACHINE))
						  )
			{
				 param_name = "pfsm";
				 implemented_by_sub_machine = true;
			}
			else
			{
				param_name = "&pfsm->data";
			}
		}
		else
		{
			param_name = "pfsm_data";
		}

		if (!implemented_by_sub_machine)
		{
			fprintf(pich->pcmd->cFile
					, ped->puser_event_data->translator
					? "\t\t%sUFMN(%s)(%s, &pevent->event_data.%s_data);\n\t\tbreak;\n"
					: "\t\t%sUFMN(translate_%s_data)(%s, &pevent->event_data.%s_data);\n\t\tbreak;\n"
					, pich->ih.pmi->modFlags & mfTranslatorsReturnEvents
					? "retVal = "
					: ""
					, ped->puser_event_data->translator
					? ped->puser_event_data->translator->name
					: pevent->name
					, param_name
					, pevent->name
				   );
		}
		else
		{
			if (FDPC(pich->pcmd->cFile, (ped->puser_event_data->translator->type_data.translator_data.flags & tf_exclusively_implemented_by_sub_machine)))
			{
				char *cp = NULL;
				fprintf(pich->pcmd->cFile
						, "\t\t%srun_%s(pfsm, pevent);\n\t\tbreak;\n"
						, pich->ih.pmi->modFlags & mfTranslatorsReturnEvents
						  ? "retVal = "
						  : ""
						, fqMachineNamePmi(ped->puser_event_data->translator->type_data.translator_data.implementingMachine->type_data.machine_pid_data.pmi, &cp)
						);
				CHECK_AND_FREE(cp);
			}
			else
			{
				fprintf(pich->pcmd->cFile
						, ped->puser_event_data->translator
						? "\t\t%sUFMN(%s)(%s, pevent);\n\t\tbreak;\n"
						: "\t\t%sUFMN(translate_%s_data)(%s, pevent);\n\t\tbreak;\n"
						, pich->ih.pmi->modFlags & mfTranslatorsReturnEvents
						? "retVal = "
						: ""
						, ped->puser_event_data->translator
						? ped->puser_event_data->translator->name
						: pevent->name
						, param_name
					   );
			}
		}

	}

	return false;
}

static bool write_sub_machine_event_data_manager_switch_case(pLIST_ELEMENT pelem, void *data)
{
	pID_INFO pevent                = (pID_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER)data;

	pEVENT_DATA ped                = &pevent->type_data.event_data;

	FSMLANG_DEVELOP_PRINTF(pich->pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	if (ped->puser_event_data)
	{
		pich->counter++;
		fprintf(pich->pcmd->cFile
				, "\tcase THIS(%s):\n"
				, pevent->name
			   );
		
		print_ancestor_case_statements(pich->pcmd->cFile, pich->pcmd, "\t", pevent->name);
		char *param_name;
		if (pich->ih.pmi->translators_implemented_by_machine)
		{
			if (ped->puser_event_data->translator
				&& (ped->puser_event_data->translator->type_data.translator_data.flags & TF_BY_MACHINE)
						  )
			{
				 param_name = "pfsm, ";
			}
			else
			{
				param_name = pich->pcmd->pmi->data ? "&pfsm->data, " : empty_str;
			}
		}
		else
		{
			param_name = pich->pcmd->pmi->data ? "pfsm_data, " : empty_str;
		}

		char *param_name1 = empty_str;
		if (FDPC(pich->pcmd->cFile, (pich->ih.pmi->modFlags & mfTranslatorImplementing))
			&& FDPC(pich->pcmd->cFile, (ped->parent_event->type_data.event_data.puser_event_data))
			&& FDPC(pich->pcmd->cFile, (ped->parent_event->type_data.event_data.puser_event_data->translator))
			&& FDPC(pich->pcmd->cFile, (ped->parent_event->type_data.event_data.puser_event_data->translator->type_data.translator_data.implementingMachine))
			&& FDPC(pich->pcmd->cFile
					, (ped->parent_event->type_data.event_data.puser_event_data->translator->type_data.translator_data.implementingMachine->type_data.machine_pid_data.pmi
					   == pich->ih.pmi))
			)
		{
			param_name1    = ", pevent_data";
			pich->ih.found = true;
		}


		if (FDPC(pich->pcmd->cFile, (ped->puser_event_data->translator->type_data.translator_data.flags & tf_exclusively_implemented_by_sub_machine)))
		{
			char *cp = NULL;
			fprintf(pich->pcmd->cFile
					, "\t\t%srun_%s(pfsm, pevent);\n"
					, TRANSLATORS_RETURN_EVENTS(pich->pcmd->pmi)
					  ? "retVal = "
					  : ""
					, fqMachineNamePmi(ped->puser_event_data->translator->type_data.translator_data.implementingMachine->type_data.machine_pid_data.pmi, &cp)
					);
			CHECK_AND_FREE(cp);
		}
		else
		{
			fprintf(pich->pcmd->cFile
					, ped->puser_event_data->translator
					  ? "\t\t%sUFMN(%s)(%spparent_data%s);\n"
					  : "\t\t%sUFMN(translate_%s_data)(%spparent_data%s);\n"
					, TRANSLATORS_DESIGNED_TO_RETURN_EVENTS(pich->pcmd->pmi)
					  ? "retVal = "
					  : ""
					, ped->puser_event_data->translator
					  ? ped->puser_event_data->translator->name
					  : pevent->name
					, param_name
					, param_name1
				   );

			if (TRANSLATORS_FORCED_TO_RETURN_EVENTS(pich->pcmd->pmi))
			{
				fprintf(pich->pcmd->cFile
						, "\t\tretVal = THIS(%s);\n"
						, pevent->name
						);
			}

			fprintf(pich->pcmd->cFile
					, "\t\tbreak;\n"
					);
		}

	}
	else if (TRANSLATORS_FORCED_TO_RETURN_EVENTS(pich->ih.pmi) && ped->parent_event)
	{
		pich->counter++;
		fprintf(pich->pcmd->cFile
				, "\tcase THIS(%s):\n"
				, pevent->name
			   );
		print_ancestor_case_statements(pich->pcmd->cFile, pich->pcmd, "\t", pevent->name);
		fprintf(pich->pcmd->cFile
				, "\t\tretVal = THIS(%s);\n"
				, pevent->name
				);
		fprintf(pich->pcmd->cFile
				, "\t\tbreak;\n"
				);
	}

	return false;
}

void defineEventDataManager(pCMachineData pcmd)
{
	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	print_event_data_manager_signature(pcmd, dod_define);

	print_event_data_manager_main_body(pcmd);

}

void defineSubMachineEventDataManager(pCMachineData pcmd)
{
	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	print_sub_machine_data_manager_signature(pcmd, dod_define);

	print_event_data_manager_main_body(pcmd);

}

static void print_event_data_manager_main_body(pCMachineData pcmd)
{
	ITERATOR_CALLBACK_HELPER ich = { 0 };

	ich.pcmd   = pcmd;
	ich.ih.pmi = pcmd->pmi;

	if (TRANSLATORS_RETURN_EVENTS(pcmd->pmi))
	{
		if (pcmd->parent_pcmd)
		{
			printFSMArtifactImplementorDebugBlock(pcmd, pcmd->pmi, "event");
		}
		fprintf(pcmd->cFile
				, "\t%s retVal = %sevent;\n"
				, translatorReturnType(pcmd)
				, pcmd->parent_pcmd ? "" : "pevent->"
			   );
	}

	fprintf(pcmd->cFile
			, "\n\tswitch(%sevent)\n\t{\n"
			, pcmd->parent_pcmd ? "" : "pevent->"
		   );

	iterate_list(pcmd->pmi->event_list
				 , pcmd->parent_pcmd
				 ? write_sub_machine_event_data_manager_switch_case
				 : write_event_data_manager_switch_case
				 , &ich
				);

	fprintf(pcmd->cFile
			, "\tdefault:\n\t\tbreak;\n\t}%s%s\n\n}\n\n"
			, (!ich.ih.found && (pcmd->pmi->modFlags & mfTranslatorImplementing))
			  ? "\n\n\t(void) pevent_data;"
			  : ""
			, TRANSLATORS_RETURN_EVENTS(pcmd->pmi) ? "\n\treturn retVal;" : ""
		   );
}

static void print_state_entry_or_exit_manager_signature(pCMachineData pcmd, pMACHINE_INFO pmi, ENTRY_OR_EXIT eoe, DECLARE_OR_DEFINE dod)
{
	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	/* Set up the parameter strings. */
	char *param_type, *param_name;
	if (FDPC(pcmd->cFile, pmi->states_implemented_by_machine != 0))
	{
		param_type = fsmType(pcmd);
		param_name = " pfsm";
	}
	else
	{
		param_type = pmi->data ? fsmDataType(pcmd) : empty_str;
		param_name = pmi->data ? " pdata" : empty_str;
	}

	fprintf(pcmd->cFile
			, "static void runAppropriate%sFunction(%s%s%s%s%s%s)%s\n"
			, eoe == eoe_entry ? "Entry" : "Exit"
			, param_type == empty_str ? "" : "p"
			, param_type
			, dod == dod_define ? param_name : ""
			, param_type == empty_str ? "" : ", "
			, stateType(pcmd)
			, dod == dod_define ? " s" : ""
			, dod == dod_define ? "\n{\n\tswitch(s)\n\t{" : ";"
		   );
}

void declareStateEntryAndExitManagers(pCMachineData pcmd, pMACHINE_INFO pmi, bool want_exit_manager)
{
	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	if (pmi->states_with_entry_fns_count)
	{
		print_state_entry_or_exit_manager_signature(pcmd, pmi, eoe_entry, dod_declare);
	}
	if (pmi->states_with_exit_fns_count && want_exit_manager)
	{
		print_state_entry_or_exit_manager_signature(pcmd, pmi, eoe_exit, dod_declare);
	}
}

static void print_state_entry_or_exit_fn_switch_case(pID_INFO pstate, pITERATOR_CALLBACK_HELPER pich, ENTRY_OR_EXIT which)
{
	pID_INFO fn        = which == eoe_entry ? pstate->type_data.state_data.entry_fn : pstate->type_data.state_data.exit_fn;
	char    *no_fn_str = which == eoe_entry ? "onEntryTo_"                          : "onExitFrom_";
	char    *param;

	FSMLANG_DEVELOP_PRINTF(pich->pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	/* set the param */
	if (pich->ih.pmi->states_implemented_by_machine)
	{
		param = (pstate->type_data.state_data.state_flags & sfImplementedBySubMachine)
			? "pfsm" 
			: pich->ih.pmi->data ? "&pfsm->data" : ""
			;
	}
	else
	{
		param = pich->ih.pmi->data ? "pdata" : "";
	}

	pich->counter++;
	fprintf(pich->pcmd->cFile
			, "\tcase STATE(%s):\n\t\t"
			, pstate->name
		   );

	fprintf(pich->pcmd->cFile
			, "UFMN(%s%s)(%s);\n\t\tbreak;\n"
			, fn ? fn->name : no_fn_str
			, fn ? ""       : pstate->name
			, param
		   );
}

static bool write_state_entry_fn_switch_case(pLIST_ELEMENT pelem, void *data)
{
	pID_INFO pstate                = (pID_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER)data;

	if (pstate->type_data.state_data.state_flags & sfHasEntryFn)
	{
		print_state_entry_or_exit_fn_switch_case(pstate, pich, eoe_entry);
	}

	return false;
}

static bool write_state_exit_fn_switch_case(pLIST_ELEMENT pelem, void *data)
{
	pID_INFO pstate                = (pID_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER)data;

	if (pstate->type_data.state_data.state_flags & sfHasExitFn)
	{
		print_state_entry_or_exit_fn_switch_case(pstate, pich, eoe_exit);
	}

	return false;
}

void defineStateEntryAndExitManagers(pCMachineData pcmd, pMACHINE_INFO pmi, bool want_exit_manager)
{
	ITERATOR_CALLBACK_HELPER ich;

	ich.ih.pmi  = pmi;
	ich.pcmd = pcmd;

	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	if (pmi->states_with_entry_fns_count)
	{
		print_state_entry_or_exit_manager_signature(pcmd, pmi, eoe_entry, dod_define);

		iterate_list(pmi->state_list, write_state_entry_fn_switch_case, &ich);

		fprintf(pcmd->cFile
				, "\tdefault:\n\t\tbreak;\n\t}\n}\n\n"
			   );
	}

	if (pmi->states_with_exit_fns_count && want_exit_manager)
	{
		print_state_entry_or_exit_manager_signature(pcmd, pmi, eoe_exit, dod_define);

		iterate_list(pmi->state_list, write_state_exit_fn_switch_case, &ich);

		fprintf(pcmd->cFile
				, "\tdefault:\n\t\tbreak;\n\t}\n}\n\n"
			   );
	}
}

static void flesh_out_sub_machine_fn_typedef(FILE *fout, pCMachineData pcmd, pMACHINE_INFO pmi, smfn_e which)
{
	if (pmi->submachines_wanting_parent_data_count)
	{
		fprintf(fout
				, ",p%s"
				, fsmDataType(pcmd)
			   );
	}

	fprintf(fout
			, ",%s"
			, subFsmFnEventType(pcmd)
		   );

	if (which == smfn_translator)
	{
		fprintf(fout
				, ",p%s"
				, machine_event_data_type(pcmd)
				);
	}


	if (pmi->heterogeneous_children)
	{
		fprintf(fout
				, ",p%s"
				, subFsmFnEventType(pcmd)
				);
	}

	fprintf(fout
			, ");\n"
			);

}

/**
 * These are downward looking
 * 
 * @author sstan (12/3/2023)
 * 
 * @param pcmd   the current writer's data structure
 * @param pmi    the current machine's data structure
 */
void printSubMachinesDeclarations(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	FSMLANG_DEVELOP_PRINTF(pcmd->subMachineHFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	FILE *fout = generate_instance ? pcmd->subMachineHFile : pcmd->pubHFile;

	ITERATOR_CALLBACK_HELPER ich = { 0 };

	ich.pcmd  = pcmd;
	ich.ih.pmi   = pmi;
	ich.ih.first = true;

	fprintf(fout, "/* Sub Machine Declarations */\n\n");
	fprintf(fout, "typedef enum {\n");

	ich.ih.fout  = fout;
	iterate_list(pmi->machine_list
				 , print_sub_machine_as_enum_member
				 , &ich
				);

	fprintf(fout
			, "\t, %s_numSubMachines\n} %s;\n\n"
			, fqMachineName(pcmd)
			, subMachineEnumType(pcmd)
		   );

	fprintf(fout
			, "typedef %s (*%s)(const void*"
			, pmi->heterogeneous_children ? "void" : subFsmFnReturnType(pcmd)
			, subMachineFnType(pcmd)
		   );

	flesh_out_sub_machine_fn_typedef(fout, pcmd, pmi, smfn_normal);

	if (pmi->translators_implemented_by_machine > 0)
	{
		fprintf(fout
				, "typedef %s (*%s)(const void*"
				, pmi->heterogeneous_children ? "void" : subFsmFnReturnType(pcmd)
				, translatorSubMachineFnType(pcmd)
			   );

		flesh_out_sub_machine_fn_typedef(fout, pcmd, pmi, smfn_translator);

	}

	fprintf(fout
			, "typedef struct _%s_sub_fsm_if_ %s, *p%s;\n"
			, nfMachineName(pcmd)
			, subFsmIfType(pcmd)
			, subFsmIfType(pcmd)
		   );

	fprintf(fout
			, "struct _%s_sub_fsm_if_\n{\n"
			, nfMachineName(pcmd)
		   );

	fprintf(fout
			, "\t%-*sfirst_event;\n"
			, (int)pcmd->sub_fsm_if_format_width
			, eventType(pcmd)
		   );

	fprintf(fout
			, "\t%-*slast_event;\n"
			, (int)pcmd->sub_fsm_if_format_width
			, eventType(pcmd)
		   );

	fprintf(fout
			, "\t%-*sconst subFSM;\n"
			, (int)pcmd->sub_fsm_if_format_width
			, subMachineFnType(pcmd)
		   );

	if (pmi->translators_implemented_by_machine > 0)
	{
		fprintf(fout
				, "\t%-*sconst translatorSubFSM;\n"
				, (int)pcmd->sub_fsm_if_format_width
				, translatorSubMachineFnType(pcmd)
			   );
	}

	if (generate_instance)
	{
		fprintf(fout
				, "\t%-*sconst (*instanceArray)[%s_numInstances];\n"
				, (int)pcmd->sub_fsm_if_format_width
				, "void *"
				, uaMachineName(pcmd)
			   );
	}
	else
	{
		fprintf(fout
				, "\t%-*sindex;\n"
				, (int)pcmd->sub_fsm_if_format_width
				, subMachineEnumType(pcmd)
			   );
	}

	fprintf(fout
			, "};\n\n"
		   );

	//ich.ih.fout  = pcmd->cFile;
	iterate_list(pmi->machine_list, declare_sub_machine_if, &ich);

	fprintf(pcmd->cFile
			, "\n"
		   );

	if (pmi->parent_event_reference_count)
	{
		declare_parent_event_reference_data_structures(pcmd, pmi);
	}

}

void printFSMMachineDebugBlock(pCMachineData pcmd, pMACHINE_INFO pmi, bool all_states)
{
	char *event_str =  ((pmi->modFlags & ACTIONS_RETURN_FLAGS) && (pmi->data_block_count == 0))
		? "event"
		: "e"
	;

	fprintf(pcmd->cFile
			, "#ifdef %s_DEBUG\n"
			, short_dbg_names ? ucMachineName(pcmd ) : ucfqMachineName(pcmd)
		   );

	fprintf(pcmd->cFile
			, "#ifndef EVENT_IS_NOT_EXCLUDED_FROM_LOG\n"
			  "#define EVENT_IS_NOT_EXCLUDED_FROM_LOG(e) ((e) == (e))\n"
			  "#endif\n"
		   );

	if (all_states)
	{
		fprintf(pcmd->cFile
				, "/*\n\tThis is here because the outer code will not loop\n"
				"\tbefore handling this new event.\n*/\n"
			   );
		fprintf(pcmd->cFile
				, "if (action_taken && (retVal != THIS(noEvent)))\n{\n"
			   );
		event_str = "retVal";
	}

	fprintf(pcmd->cFile
			, "if (EVENT_IS_NOT_EXCLUDED_FROM_LOG(%s))\n{\n"
			, event_str
		   );

	if (short_dbg_names && add_machine_name)
	{
		fprintf(pcmd->cFile
				, "\tDBG_PRINTF(\"%s%s: event: %%s; %sstate: %%s\"\n,"
				, pmi->name->name
				, (num_instances > 1) ? "[%u]" : ""
				, pmi->modFlags & mfActionsReturnStates ? "start " : ""
			   );
	}
	else
	{
		fprintf(pcmd->cFile
				, "\tDBG_PRINTF(\"%sevent: %%s; %sstate: %%s\"\n,"
				, (num_instances > 1) ? "instance: %u; " : ""
				, pmi->modFlags & mfActionsReturnStates ? "start " : ""
			   );
	}

	fprintf(pcmd->cFile
			, "%s%s_EVENT_NAMES[%s]\n,%s_STATE_NAMES[pfsm->state]\n);\n}\n"
			, (num_instances > 1) ? "pfsm->instance\n," : ""
			, ucMachineName(pcmd)
			, event_str
			, ucMachineName(pcmd)
		   );

	if (all_states)
	{
		fprintf(pcmd->cFile
				, "}\n"
			   );
	}

	fprintf(pcmd->cFile
			, "#endif\n\n"
		   );

}

void printFSMSubMachineDebugBlock(pCMachineData pcmd, pMACHINE_INFO pmi, bool all_states)
{
	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	char *event_str = (FDPC(pcmd->cFile,!(pmi->modFlags & ACTIONS_RETURN_FLAGS)) || FDPC(pcmd->cFile, TRANSLATORS_RETURN_EVENTS(pmi))) ? "e" : "event";

	fprintf(pcmd->cFile
			, "#ifdef %s_DEBUG\n"
			, short_dbg_names ? ucMachineName(pcmd ) : ucfqMachineName(pcmd)
		   );

	fprintf(pcmd->cFile
			, "#ifndef EVENT_IS_NOT_EXCLUDED_FROM_LOG\n"
			  "#define EVENT_IS_NOT_EXCLUDED_FROM_LOG(e) ((e) == (e))\n"
			  "#endif\n"
		   );

	if (all_states)
	{
		fprintf(pcmd->cFile
				, "if (action_taken)\n{\n"
			   );
		event_str = "retVal";
	}

	/* the local machine */
	fprintf(pcmd->cFile
			, "if ((EVENT_IS_NOT_EXCLUDED_FROM_LOG(%s))\n"
			, event_str
		   );
	fprintf(pcmd->cFile
			, "    && (%s >= THIS(firstEvent))\n    && (%s < THIS(noEvent))\n   )\n{\n"
			, event_str
			, event_str
		   );

	fprintf(pcmd->cFile, "\tDBG_PRINTF(\"");

	if (short_dbg_names && add_machine_name)
	{
		fprintf(pcmd->cFile
				, "%s%s: "
				, pmi->name->name
				, (num_instances > 1) ? "[%u]" : ""
			   );
	}
	else
	{
		fprintf(pcmd->cFile
				, "%s"
				, (num_instances > 1) ? "instance: %u; " : ""
				);
	}

	fprintf(pcmd->cFile
			, "event: %%s; state: %%s\"\n,"
			);

	fprintf(pcmd->cFile
			, "%s%s_EVENT_NAMES[%s - THIS(firstEvent)]\n,%s_STATE_NAMES[pfsm->state]\n);\n}\n"
			, (num_instances > 1) ? "pfsm->instance\n," : ""
			, ucMachineName(pcmd)
			, event_str
			, ucMachineName(pcmd)
		   );

	if (all_states)
	{
		fprintf(pcmd->cFile
				, "}\n"
			   );
	}

	fprintf(pcmd->cFile
			, "#endif\n\n"
		   );

}

void print_transition_for_assignment_to_state_var(pMACHINE_INFO pmi, pID_INFO ptransition, char *event, FILE *fout)
{
	char *format_str;
	char *event_str = "";

	if (ptransition->type == STATE)
	{
		if (pmi->modFlags & mfActionsReturnStates)
		{
			format_str = "UFMN(transitionTo%s)(pfsm)";
		}
		else
		{
			format_str = "STATE(%s%s)";
		}
	}
	else
	{
		if (pmi->modFlags & mfActionsReturnStates)
		{
			format_str = "UFMN(%s%s)(pfsm)";
		}
		else
		{
			format_str = "UFMN(%s)(pfsm,THIS(%s))";
			event_str  = event;
		}
	}

	fprintf(fout
			, format_str
			, ptransition->name
			, event_str
		   );
}

void writeNoTransition(pCMachineData pcmd, pMACHINE_INFO pmi)
{
	FSMLANG_DEVELOP_PRINTF(pcmd->cFile, "/* %s */\n", __func__);

	fprintf(pcmd->cFile
			, "\nTR_FN_RETURN_TYPE __attribute__((weak)) UFMN(noTransitionFn)(p%s pfsm"
			, fsmType(pcmd)
		   );
	if (pmi->modFlags & mfActionsReturnStates)
	{
		fprintf(pcmd->cFile, ")\n{\n");

		fprintf(pcmd->cFile
				, "\t%s(\"%%s\\n\", __func__);\n"
				, core_logging_only ? "NON_CORE_DEBUG_PRINTF" : "DBG_PRINTF"
			   );
		fprintf(pcmd->cFile
				, "\t(void) pfsm;\n\treturn STATE(noTransition)"
			   );
	}
	else
	{
		fprintf(pcmd->cFile
				, ", %s e)\n{\n"
				, eventType(pcmd)
			   );
		fprintf(pcmd->cFile, "\t(void) e;\n");
		fprintf(pcmd->cFile
				, "\t%s(\"%%s\\n\", __func__);\n"
				, core_logging_only ? "NON_CORE_DEBUG_PRINTF" : "DBG_PRINTF"
			   );
		fprintf(pcmd->cFile, "\treturn pfsm->state");
	}
	fprintf(pcmd->cFile, ";\n}\n\n");
}

void writeReentrantPrologue(pCMachineData pcmd)
{
	if (pcmd->pmi->modFlags & mfReentrant)
	{
		fprintf(pcmd->cFile, "\n\n#ifdef FSM_START_CRITICAL\n");
		fprintf(pcmd->cFile, "\tFSM_START_CRITICAL;\n");
		fprintf(pcmd->cFile, "#endif\n\n");
	}
}

void writeReentrantEpilogue(pCMachineData pcmd)
{
	if (pcmd->pmi->modFlags & mfReentrant)
	{
		fprintf(pcmd->cFile, "\n\n#ifdef FSM_END_CRITICAL\n");
		fprintf(pcmd->cFile, "\tFSM_END_CRITICAL;\n");
		fprintf(pcmd->cFile, "#endif\n\n");
	}
}

void writeCMachineFN(pFSMOutputGenerator pfsmog, pMACHINE_INFO pmi)
{
	pFSMCOutputGenerator pfsmcog = (pFSMCOutputGenerator)pfsmog;
	if (output_make_recipe && !pfsmcog->pcmd->parent_pcmd)
	{
		if (pfsmcog->pcmd->weakFunctionsCName)
		{
			printf("%s ", pfsmcog->pcmd->weakFunctionsCName);
		}

		printf("%s: %s.fsm "
			   , pfsmcog->pcmd->cName
			   , inputFileName
			  );

		print_included_files_list();

		printf("\n");
	}

	if (output_make_recipe || output_header_files)
	{
		for (CREATED_FILES cf = cf_first; cf < cf_numCreatedFiles; cf++)
		{
			//if this machine has no sub-machines, skip _submach.h
			//if this machine has no sub-machines, skip _instance_macros.h
			if (!pmi->machine_list)
			{
				if ((cf == cf_subMachineH)
					|| (cf == cf_instanceMacrosH)
				   )
				{
					continue;
				}
			}

			//sub machines do not have public headers
			//sub machines do not have event headers
			if (pfsmcog->pcmd->parent_pcmd)
			{
				if ((cf == cf_pubH)
					|| (cf == cf_eventsH)
				   )
				{
					continue;
				}
			}

			//event data files only exist in a special case
			if ((cf == cf_eventDataH)
				&& (pmi->parent || (pmi->translators_implemented_by_machine == 0))
				)
			{
				continue;
			}

			//special source file rules
			if ((cf == cf_c) || (cf == cf_weakFunctionsC))
			{
				//skip when outputting headers
				//skip when outputing top-level, since we dealt with that above
				if (output_header_files || !pfsmcog->parent_fsmcog)
				{
					continue;
				}
			}

			if (pfsmcog->pcmd->file_name_array[cf])
			{
				printf("%s ", pfsmcog->pcmd->file_name_array[cf]);
			}
		}
	}
	else
	{
		printf("%s ", pfsmcog->pcmd->cName);
		if (pfsmcog->pcmd->weakFunctionsCName)
		{
			printf("%s ", pfsmcog->pcmd->weakFunctionsCName);
		}
	}

	if (pmi->machine_list)
	{
		write_machines(pmi->machine_list, pfsmog->fsmogFactory, pfsmog);
	}

	if (output_make_recipe && !pfsmcog->pcmd->parent_pcmd)
	{
		printf(": %s\n"
			   , pfsmcog->pcmd->cName
			  );
	}

}

static bool possibly_add_macro_parameter(pLIST_ELEMENT pelem, void *data)
{
	pMACHINE_INFO pmi  = (pMACHINE_INFO)pelem->mbr;
	pCMachineData pcmd = (pCMachineData)data;
	char          *name;

	if (pmi->data)
	{
		fprintf(pcmd->parent_pcmd ? pcmd->parent_pcmd->instanceMacrosHFile : pcmd->pubHFile
				, ", D_%s"
				, fqMachineNamePmi(pmi, &name)
			   );

		CHECK_AND_FREE(name);
	}

	iterate_list(pmi->machine_list
				 , possibly_add_macro_parameter
				 , pcmd
				);

	return false;
}

static bool possibly_invoke_sub_machine_macro(pLIST_ELEMENT pelem, void *data)
{
	pMACHINE_INFO pmi  = (pMACHINE_INFO)pelem->mbr;
	pCMachineData pcmd = (pCMachineData)data;
	char          *name;

	fprintf(pcmd->parent_pcmd ? pcmd->parent_pcmd->instanceMacrosHFile : pcmd->pubHFile
			, "%s_INSTANCE(A%s"
			, ucfqMachineNamePmi(pmi, &name)
			, pmi->parent->states_implemented_by_machine ?  ", &(A)" : ""
		   );
	CHECK_AND_FREE(name);

	if (pmi->data)
	{
		fprintf(pcmd->parent_pcmd ? pcmd->parent_pcmd->instanceMacrosHFile : pcmd->pubHFile
				, ", D_%s"
				, fqMachineNamePmi(pmi, &name)
			   );

		CHECK_AND_FREE(name);
	}

	iterate_list(pmi->machine_list
				 , possibly_add_macro_parameter
				 , pcmd
				);

	fprintf(pcmd->parent_pcmd ? pcmd->parent_pcmd->instanceMacrosHFile : pcmd->pubHFile
			, ")\\\n"
		   );

	return false;
}

static bool print_pointers_to_sub_machines(pLIST_ELEMENT pelem, void *data)
{
	pMACHINE_INFO pmi  = (pMACHINE_INFO)pelem->mbr;
	pCMachineData pcmd = (pCMachineData)data;
	char          *name;

	fprintf(pcmd->parent_pcmd ? pcmd->parent_pcmd->instanceMacrosHFile : pcmd->pubHFile
			, "\t%sp##A##_%s"
			, pelem->ordinal ? ", " : "  "
			, nuMachineNamePmi(pmi, &name)
		   );

	CHECK_AND_FREE(name);

	return false;
}

static void print_instance_selection_find(pCMachineData pcmd)
{
	fprintf(pcmd->cFile
			, "\t\t\t\tconst void * pinstance =  "
		   );


	if (generate_instance)
	{
		fprintf(pcmd->cFile
				, "(*((*pfsm->subMachineArray)[machineIterator])->instanceArray)[pfsm->instance];\n"
			   );
	}
	else
	{
		fprintf(pcmd->cFile
				, "(*pfsm->subMachines)[machineIterator];\n"
			   );
	}
}

static void print_instance_selection_share(pCMachineData pcmd)
{
	fprintf(pcmd->cFile
			, "\t\tconst void * pinstance =  "
		   );

	if (generate_instance)
	{
		fprintf(pcmd->cFile
				, "(*(*pcurrent_sharer)->psub_fsm_if->instanceArray)[pfsm->instance];\n"
			   );
	}
	else
	{
		fprintf(pcmd->cFile
				, "(*pfsm->subMachines)[(*pcurrent_sharer)->psub_fsm_if->index];\n"
			   );
	}

}

static bool print_doxygen_return_statement(pLIST_ELEMENT pelem, void *data)
{
	pID_INFO                  pid  = (pID_INFO)pelem->mbr;
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER)data;

	fprintf(pich->pcmd->hFile
			, "@return %s\n"
			, pid->name
		   );

	return false;
}

static void print_artifact_implementing_machine_run_function_signature(pCMachineData pcmd_parent
																	   , pMACHINE_INFO pmi_this
																	   , FILE *fout
																	   , DECLARE_OR_DEFINE dod
																	   )
{
	char *cp = NULL;
	fprintf(fout
			, "%s run_%s(p%s%s,%s%s)%s"
			, subFsmFnReturnType(pcmd_parent)
			, fqMachineNamePmi(pmi_this,&cp)
			, fsmType(pcmd_parent)
			, dod == dod_define ? " pfsm" : ""
			, pmi_this->modFlags & mfTranslatorImplementing
			  ? fsmFnEventType(pcmd_parent)
			  : subFsmFnEventType(pcmd_parent)
			, dod == dod_define 
			  ? pmi_this->modFlags & mfTranslatorImplementing
			    ? " pevent"
			    : " event"
			  : ""
			, dod == dod_define ? "\n{\n" : ";\n"
			);
	CHECK_AND_FREE(cp);
}

static bool declare_artifact_implementing_machine_run_function(pLIST_ELEMENT pelem, void *data)
{
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER) data;
	pMACHINE_INFO             pmi  = (pMACHINE_INFO) pelem->mbr;

	if (pmi->modFlags & ARTIFACTS_IMPLEMENTING_FLAGS)
	{
		print_artifact_implementing_machine_run_function_signature(pich->pcmd, pmi, pich->ih.fout, dod_declare);
	}

	return false;
}

static bool define_artifact_implementing_machine_run_function(pLIST_ELEMENT pelem, void *data)
{
	pITERATOR_CALLBACK_HELPER pich = (pITERATOR_CALLBACK_HELPER) data;
	pMACHINE_INFO             pmi  = (pMACHINE_INFO) pelem->mbr;

	if (pmi->modFlags & ARTIFACTS_IMPLEMENTING_FLAGS)
	{
		print_artifact_implementing_machine_run_function_signature(pich->pcmd, pmi, pich->ih.fout, dod_define);

		char *name = NULL;

		nfMachineNamePmi(pmi, &name);

		if (pich->ih.pmi->heterogeneous_children)
		{
			fprintf(pich->pcmd->cFile
					, "\n\t%s return_event = THIS(noEvent);\n"
					, subFsmFnReturnType(pich->pcmd)
				   );
		}

		fprintf(pich->pcmd->cFile
				, "\n\tconst void * pinstance = "
				);

		if (generate_instance)
		{
			fprintf(pich->pcmd->cFile
					, "(*%s_sub_fsm_if.instanceArray)[pfsm->instance];"
					, name
					);
		}
		else
		{
			fprintf(pich->pcmd->cFile
					, "(*pfsm->subMachines)[%s_e];"
					, name
					);
		}
		fprintf(pich->pcmd->cFile
				, "\n\t%s(*%s_sub_fsm_if.%s)(pinstance,%s%s%s);\n"
				, pich->ih.pmi->heterogeneous_children
				  ? ""
				  : pich->ih.pmi->modFlags & ACTIONS_RETURN_FLAGS ? "" : "return "
				, name
				, pmi->modFlags & mfTranslatorImplementing
				  ? "translatorSubFSM"
				  : "subFSM"
				, pich->ih.pmi->submachines_wanting_parent_data_count ? "&pfsm->data," : ""
				, pmi->modFlags & mfTranslatorImplementing
				  ? " pevent->event, &pevent->event_data"
				  : " event"
				, pich->ih.pmi->heterogeneous_children ? ", &return_event" : ""
				);
		CHECK_AND_FREE(name);

		fprintf(pich->pcmd->cFile
				, "%s\n}\n\n"
				, (pich->ih.pmi->heterogeneous_children && !(pich->ih.pmi->modFlags & ACTIONS_RETURN_FLAGS))
				  ? "\n\treturn return_event;"
				  : ""
				);
	}

	return false;
}

static void declare_artifact_implementing_machine_run_functions(pCMachineData pcmd)
{
	ITERATOR_CALLBACK_HELPER ich = {0};
	ich.ih.fout = generate_instance ? pcmd->subMachineHFile : pcmd->pubHFile;
	ich.pcmd    = pcmd;

	FSMLANG_DEVELOP_PRINTF(ich.ih.fout, "/* FSMLANG DEVELOP: %s */\n", __func__);

	iterate_list(pcmd->pmi->machine_list
				 , declare_artifact_implementing_machine_run_function
				 , &ich
				 );

}

void define_artifact_implementing_machine_run_functions(pCMachineData pcmd)
{
	ITERATOR_CALLBACK_HELPER ich = {0};
	ich.ih.fout = pcmd->cFile;
	ich.pcmd    = pcmd;
	ich.ih.pmi  = pcmd->pmi;

	FSMLANG_DEVELOP_PRINTF(ich.ih.fout, "/* FSMLANG DEVELOP: %s */\n", __func__);

	iterate_list(pcmd->pmi->machine_list
				 , define_artifact_implementing_machine_run_function
				 , &ich
				 );

}

void printFSMArtifactImplementorDebugBlock(pCMachineData pcmd, pMACHINE_INFO pmi, char *event_str)
{
	fprintf(pcmd->cFile
			, "#ifdef %s_DEBUG\n"
			, short_dbg_names ? ucMachineName(pcmd ) : ucfqMachineName(pcmd)
		   );

	fprintf(pcmd->cFile
			, "#ifndef EVENT_IS_NOT_EXCLUDED_FROM_LOG\n"
			  "#define EVENT_IS_NOT_EXCLUDED_FROM_LOG(e) ((e) == (e))\n"
			  "#endif\n"
		   );

	fprintf(pcmd->cFile
			, "if (EVENT_IS_NOT_EXCLUDED_FROM_LOG(%s))\n{\n"
			, event_str
		   );

	fprintf(pcmd->cFile
			, "\tchar *translating = \"%s: translating event: \";\n"
			, machineName(pcmd)
			);

	print_ancestor_debug_blocks(pcmd->cFile, pcmd, pcmd, event_str);

	fprintf(pcmd->cFile
			, "}\n"
			);
	
	fprintf(pcmd->cFile
			, "#endif\n\n"
		   );
}

