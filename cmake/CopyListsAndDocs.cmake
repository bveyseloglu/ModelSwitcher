# Copies the model list, if there is one, the README, the documentation and the licenses from FROM to TO, the folder of the program.
if(EXISTS "${FROM}/models.json")
    file(COPY "${FROM}/models.json" DESTINATION "${TO}")
endif()
file(COPY "${FROM}/README.md" "${FROM}/docs" "${FROM}/licenses" DESTINATION "${TO}")
file(COPY_FILE "${FROM}/LICENSE" "${TO}/licenses/LICENSE.txt" ONLY_IF_DIFFERENT)
