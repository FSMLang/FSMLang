/**
*  fsm_c_utils.c
*
*    Additional (cf ancestry.[ch]) ancestry functions.
*
*    FSMLang (fsm) - A Finite State Machine description language.
*    Copyright (C) 2026  Steven Stanton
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

#include "fsm_c_utils.h"

#include "ancestry.h"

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

static void print_event_debug_block(FILE*,pCMachineData,pCMachineData,char*);

pCMachineData ultimatePcmdAncestor(pCMachineData pcmd)
{
	return pcmd->parent_pcmd
			? ultimatePcmdAncestor(pcmd->parent_pcmd)
			: pcmd
			;
}

unsigned count_generations(pCMachineData pcmd)
{
	unsigned num_generations = 0;
	for (pCMachineData pcmd_iterator = pcmd->parent_pcmd;
		 pcmd_iterator;
		 pcmd_iterator = pcmd_iterator->parent_pcmd
		 )
	{
		num_generations++;
	}

	return num_generations;
}

pCMachineData nth_generation(pCMachineData pcmd, unsigned generation)
{
	pCMachineData nth_generation = pcmd;
	for (unsigned gen_count = generation;
		 gen_count && nth_generation;
		 gen_count--
		)
	{
		nth_generation = nth_generation->parent_pcmd;
	}
	return nth_generation;
}

void print_ancestor_macro(FILE *fout, pCMachineData pcmd)
{
	if (pcmd->parent_pcmd)
	{
		fprintf(fout, "PARENT");
		if (pcmd->parent_pcmd->parent_pcmd)
		{
			fprintf(fout, "_");
			print_ancestor_macro(fout, pcmd->parent_pcmd);
		}
	}
}

void define_ancestor_macros(FILE *fout, pCMachineData pcmd)
{
	pCMachineData pcmd_iterator;
	unsigned      num_generations;
	for (pcmd_iterator = pcmd, num_generations = count_generations(pcmd);
		 pcmd_iterator && pcmd_iterator->parent_pcmd;
		 pcmd_iterator = pcmd_iterator->parent_pcmd, num_generations--
		)
	{
		fprintf(fout
				, "#undef "
				);
		print_ancestor_macro(fout, pcmd_iterator);
		fprintf(fout
				, "\n#define "
				);
		print_ancestor_macro(fout, pcmd_iterator);
		fprintf(fout
				, "(A) %s_##A\n"
				, fqMachineName(nth_generation(pcmd, num_generations))
			   );
	}
}

void print_ancestor_case_statements(FILE *fout, pCMachineData pcmd, char *indent, char *name)
{
	for (pCMachineData pcmd_iterator = pcmd;
		 pcmd_iterator && pcmd_iterator->parent_pcmd;
		 pcmd_iterator = pcmd_iterator->parent_pcmd
		)
	{
		fprintf(fout
				, "%scase "
				, indent
				);
		print_ancestor_macro(fout, pcmd_iterator);
		fprintf(fout
				, "(%s):\n"
				, name
				);
	}
}

void print_ancestor_debug_blocks(FILE *fout
								 , pCMachineData orig_pcmd
								 , pCMachineData pcmd
								 , char *event_str
								 )
{
	FSMLANG_DEVELOP_PRINTF(fout
						   , "/* FSMLANG_DEVELOP: %s */\n"
						   , __func__
						   );

	if (pcmd->parent_pcmd)
	{
		print_ancestor_debug_blocks(fout, orig_pcmd, pcmd->parent_pcmd, event_str);
	}

	print_event_debug_block(fout, orig_pcmd, pcmd, event_str);
}

static void print_event_debug_block(FILE *fout
									, pCMachineData orig_pcmd
									, pCMachineData pcmd
									, char *event_str
									)
{
	FSMLANG_DEVELOP_PRINTF(fout
						   , "/* FSMLANG_DEVELOP: %s */\n"
						   , __func__
						   );

	fprintf(fout
			, "\t%sif ("
			, pcmd->parent_pcmd ? "else " : ""
			);

	print_event_conditional(fout, pcmd, event_str, false);

	fprintf(fout
			, ")\n\t{\n"
			);

	if (pcmd != orig_pcmd)
	{
		fprintf(fout
				, "\n\t\t#ifdef %s_DEBUG\n"
				, short_dbg_names ? ucMachineName(pcmd) : ucfqMachineName(pcmd)
			   );

		fprintf(fout
				, "\t\textern char * %s_EVENT_NAMES[];\n"
				, ucMachineName(pcmd)
			   );
	}

	fprintf(fout, "\t\tDBG_PRINTF(\"");
	fprintf(fout, "%%s%%s\"\n");
	fprintf(fout, "\t             , translating\n");
	fprintf(fout, "\t             , %s_EVENT_NAMES[%s - %s(firstEvent)]\n"
			, ucMachineName(pcmd)
			, event_str
			, ucnuMachineName(pcmd)
			);
	fprintf(fout, "\t            );\n");

	if (pcmd != orig_pcmd)
	{
		fprintf(fout
				, "\t\t#endif\n"
				);
	}

	fprintf(fout
			, "\t}\n"
			);

}

void print_event_conditional(FILE *fout, pCMachineData pcmd, char *event_str, bool ancestor)
{
	FSMLANG_DEVELOP_PRINTF(fout
						   , "/* FSMLANG_DEVELOP: %s */\n"
						   , __func__
						   );

	/*
	This conditional protects from -Wtype-limits, which
	   is given when the enum range makes this test redundant.
	*/
	if ((pcmd->parent_pcmd && pcmd->parent_pcmd->parent_pcmd)
		&& (pcmd->pmi->event_list->count > 1)
		)
	{
		fprintf(fout
				, "(%s >= "
				, event_str
			   );
		ancestor
			? print_ancestor_macro(fout, pcmd) 
			: (void) fprintf(fout, "%s", ucnuMachineName(pcmd))
			;
		fprintf(fout
				, "(firstEvent)) && "
			   );
	}

	fprintf(fout
			,"(%s < "
			, event_str
			);
	ancestor
		? print_ancestor_macro(fout, pcmd) 
		: (void) fprintf(fout, "%s", ucnuMachineName(pcmd))
		;
	fprintf(fout
			, "(%s))%s"
			, (pcmd->parent_pcmd
			   || (!pcmd->parent_pcmd && !(pcmd->pmi->modFlags & ACTIONS_RETURN_FLAGS))
			  )
			  ? "noEvent"
			  : "numEvents"
			, ancestor ? ")\n" : ""
		   );

}

void print_ancestor_event_conditionals(FILE *fout, pCMachineData pcmd, char *indent, char *event_str)
{
	FSMLANG_DEVELOP_PRINTF(fout, "/* FSMLANG_DEVELOP: %s */\n", __func__);

	for (pCMachineData pcmd_iterator = pcmd;
		 pcmd_iterator && pcmd_iterator->parent_pcmd;
		 pcmd_iterator = pcmd_iterator->parent_pcmd
		)
	{
		fprintf(fout
				, "%s%s   || ("
				, pcmd_iterator == pcmd ? "\n" : ""
				, indent
				);

		print_event_conditional(fout, pcmd_iterator, event_str, true);

	}

}

void initialize_data_types_array(pCMachineData pcmd)
{
	if (pcmd && pcmd->pmi && pcmd->pmi->event_list)
	{
		pcmd->event_data_types = (char **) calloc(pcmd->pmi->event_list->count, sizeof(char*));
	}
}

void destroy_data_types_array(pCMachineData pcmd)
{
	if (pcmd && pcmd->event_data_types && pcmd->pmi->event_list)
	{
		for (unsigned edt = 0; edt < pcmd->pmi->event_list->count; edt++)
		{
			if (pcmd->event_data_types[edt])
			{
				free(pcmd->event_data_types[edt]);
			}
		}
		free(pcmd->event_data_types);
	}
}

char* event_data_type(pID_INFO pevent, pCMachineData pcmd)
{
	FILE *tmp;
	if (!pcmd->event_data_types[pevent->order])
	{
		if (NULL != (tmp = tmpfile()))
		{
			streamHungarianToUnderbarCaps(tmp, pcmd->pmi->name->name);
			streamHungarianToUnderbarCaps(tmp, "_");
			streamHungarianToUnderbarCaps(tmp, pevent->name);
			streamHungarianToUnderbarCaps(tmp, "_DATA");

			pcmd->event_data_types[pevent->order] = create_string_from_file(tmp, NULL);
		}
	}

	return pcmd->event_data_types[pevent->order];
}

char* machine_event_data_type(pCMachineData pcmd)
{
	FILE *tmp;
	if (!pcmd->event_data_type)
	{
		if (NULL != (tmp = tmpfile()))
		{
			fprintf(tmp,"%s_EVENT_DATA"
					,fsmType(pcmd)
					);
			pcmd->event_data_type = create_string_from_file(tmp, NULL);
		}
	}

	return pcmd->event_data_type;
}

/**
 * Select certain output strings from the source machine to be
 * used in the destination machine.
 *
 * It is expected that the source is the parent of the
 * destination.
 * 
 * @author Steven Stanton (12/11/2026)
 * 
 * @param dest   Machine data structure to receive string
 *  			 pointers.
 * @param src    Machine data structure giving the string
 *  			 pointers.
 */
void select_output_strings(pCMachineData dest, pCMachineData src)
{
	dest->fsm_fn_event_type       = src->event_type;
	dest->event_type              = src->event_type;

	if ((dest->pmi->modFlags & ARTIFACTS_IMPLEMENTING_FLAGS)
		&& (dest->pmi->modFlags & ACTIONS_RETURN_FLAGS)
		)
	{
		dest->sub_fsm_fn_event_type   = src->sub_fsm_fn_event_type;
	}
	else
	{
		if (!(dest->pmi->modFlags & mfActionsReturnStates))
		{
			dest->action_return_type      = src->action_return_type;
		}

		dest->sub_fsm_fn_event_type   = src->sub_fsm_fn_event_type;
		dest->instance_type           = src->instance_type;
		dest->sub_fsm_fn_return_type  = src->sub_fsm_fn_return_type;
	}

}

